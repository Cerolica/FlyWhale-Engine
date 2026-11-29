#include "fwpch.h"
#include "VFS.h"

namespace FlyWhale
{

    std::unordered_map<std::string, std::filesystem::path> VFS::s_MountPoints;

    void VFS::Init()
    {
        s_MountPoints.clear();
    }

    void VFS::Shutdown()
    {
        s_MountPoints.clear();
    }

    void VFS::Mount(const std::string&  virtualRoot, const std::filesystem::path& physicalPath)
    {
        s_MountPoints[virtualRoot] = std::filesystem::weakly_canonical(physicalPath);
    }

    void VFS::Unmount(const std::string& virtualRoot)
    {
        s_MountPoints.erase(virtualRoot);
    }

    std::filesystem::path VFS::ResolvePath(const std::string& virtualPath)
    {
        const size_t delimiterPos = virtualPath.find("://");
        if (delimiterPos == std::string::npos)
            return std::filesystem::path(virtualPath);
        
        std::string root = virtualPath.substr(0, delimiterPos);
        std::string relativePath = virtualPath.substr(delimiterPos + 3);

        auto it = s_MountPoints.find(root);
        if (it == s_MountPoints.end())
        {
            FW_CORE_ERROR("VFS: Mount point '{0}' not found for path '{1}'!", root, virtualPath);
            FW_CORE_ASSERT(false, "VFS: Mount point not found!");
            return {};
        }

        // why do this work though, such bullshit syntax
        return it->second / relativePath;
    }

    std::string VFS::ToVirtualPath(const std::filesystem::path& physicalPath)
    {
        std::filesystem::path canonicalTarget = std::filesystem::weakly_canonical(physicalPath);

        for (const auto& [root, mountPath] : s_MountPoints)
        {
            auto rel = std::filesystem::relative(canonicalTarget, mountPath);
            std::string relStr = rel.generic_string();
            // Checking rel.native()[0] != '.' falsely rejects valid relative paths like .gitignore or .editorconfig. 
            // Check for ".." instead
            if (!relStr.empty() && relStr != "." && relStr.rfind("..", 0) != 0)
            {
                return root + "://" + relStr;
            }
        }

        return physicalPath.generic_string();
    }

    bool VFS::Exists(const std::string& virtualPath)
    {
        auto resolved = ResolvePath(virtualPath);
        return !resolved.empty() && std::filesystem::exists(resolved);
    }

    std::vector<uint8_t> VFS::ReadBytes(const std::string& virtualPath)
    {
        auto resolved = ResolvePath(virtualPath);
        std::ifstream stream(resolved, std::ios::binary | std::ios::ate);
        if (!stream)
            return {};
        
        std::streampos end = stream.tellg();
        stream.seekg(0, std::ios::beg);
        size_t size = static_cast<size_t>(end - stream.tellg());
        if (size == 0)
            return {};
        
        std::vector<uint8_t> buffer(size);
        stream.read(reinterpret_cast<char*>(buffer.data()), size);

        return buffer;
    }

    std::string VFS::ReadText(const std::string& virtualPath)
    {
        auto resolved = ResolvePath(virtualPath);
        std::ifstream stream(resolved, std::ios::in | std::ios::binary);
        if (!stream)
            return {};
        
        return std::string((std::istreambuf_iterator<char>(stream)),
                           std::istreambuf_iterator<char>());
    }

}