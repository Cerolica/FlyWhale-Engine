/*
    VFS stand for Virtual File System

    That's all
*/
#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace FlyWhale
{

    class VFS
    {
    public:
        static void Init();
        static void Shutdown();

        // Mounts a virtual prefix (e.g., "assets" or "engine") to a physical directory on disk
        static void Mount(const std::string&  virtualRoot, const std::filesystem::path& physicalPath);
        static void Unmount(const std::string& virtualRoot);

        // Resolves "assets://textures/foo.png" -> "<physical_assets_dir>/textures/foo.png"
        // If no "://" prefix is present, returns the path as-is.
        static std::filesystem::path ResolvePath(const std::string& virtualPath);

        // Converts a physical path back to a virtual path (useful for Editor Asset Registry)
        static std::string ToVirtualPath(const std::filesystem::path& physicalPath);

        static bool Exists(const std::string& virtualPath);
        static std::vector<uint8_t> ReadBytes(const std::string& virtualPath);
        static std::string ReadText(const std::string& virtualPath);
    private:
        static std::unordered_map<std::string, std::filesystem::path> s_MountPoints;
    };
}