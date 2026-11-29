/*
    UUID stand for Universally Unique Indentifier

    That's all
*/
#pragma once

#include <cstdint>
#include <functional>

namespace FlyWhale
{

    class UUID
    {
    public:
        UUID(); // Generates a new random 64-bit UUID
        UUID(uint64_t uuid);
        UUID(const UUID&) = default;

        operator uint64_t() const { return m_UUID; }

        bool operator==(const UUID& other) const { return m_UUID == other.m_UUID; }
        bool operator!=(const UUID& other) const { return m_UUID != other.m_UUID; }
    private:
        uint64_t m_UUID;
    };
}

// Allow UUID to be used as a key in std::unordered_map / std::unordered_set
// (idk how it work)
namespace std
{
    template<>
    struct hash<FlyWhale::UUID>
    {
        std::size_t operator()(const FlyWhale::UUID& uuid) const noexcept
        {
            return std::hash<uint64_t>()(static_cast<uint64_t>(uuid));
        }
    };
}