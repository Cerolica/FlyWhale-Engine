#pragma once

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Core/Log.h"
#include <cstdint>
#include <cstring>

namespace FlyWhale
{

    struct Buffer
    {
        uint8_t* Data = nullptr;
        uint64_t Size = 0;

        Buffer() = default;

        Buffer(uint64_t size)
        {
            Allocate(size);
        }

        Buffer(const void* data, uint64_t size)
            : Data((uint8_t*)data), Size(size) {}
        
        // Deep-copy helper: allocates new memory and copies the source bytes
        static Buffer Copy(const Buffer& other)
        {
            Buffer result(other.Size);
            if (other.Data && other.Size > 0)
                memcpy(result.Data, other.Data, other.Size);
            return result;
        }

        static Buffer Copy(const void* data, uint64_t size)
        {
            Buffer result(size);
            if (data && size > 0)
                memcpy(result.Data, data, size);
            return result;
        }

        void Allocate(uint64_t size)
        {
            Release();

            if (size == 0)
                return;

            Data = new uint8_t[size];
            Size = size;
        }

        void Release()
        {
            delete[] Data;
            Data = nullptr;
            Size = 0;
        }

        void ZeroInitialize()
        {
            if (Data && Size > 0)
                memset(Data, 0, Size);
        }

        // Read a typed reference at a specific byte offset
        template<typename T>
        T& Read(uint64_t offset = 0)
        {
            FW_CORE_ASSERT(offset + sizeof(T) <= Size, "Buffer read out of bounds!");
            return *(T*)((uint8_t*)Data + offset);
        }

        template<typename T>
        const T& Read(uint64_t offset = 0) const
        {
            FW_CORE_ASSERT(offset + sizeof(T) <= Size, "Buffer read out of bounds!");
            return *(const T*)((const uint8_t*)Data + offset);
        }

        // Read raw bytes from a specific byte offset
        uint8_t* ReadBytes(uint64_t size, uint64_t offset) const
        {
            FW_CORE_ASSERT(offset + size <= Size, "Buffer overflow!");
            uint8_t* buffer = new uint8_t[size];
            memcpy(buffer, (uint8_t*)Data + offset, size);
            return buffer;
        }

        // Write raw bytes into the buffer at a specific byte offset
        void Write(const void* data, uint64_t size, uint64_t offset = 0)
        {
            FW_CORE_ASSERT(offset + size <= Size, "Buffer write out of bounds!");
            memcpy((uint8_t*)Data + offset, data, size);
        }

        // Cast the underlying pointer to any type (e.g., uint32_t* for SPIR-V bytecode)
        template<typename T>
        T* As()
        {
            return (T*)Data;
        }

        template<typename T>
        const T* As() const
        {
            return (const T*)Data;
        }

        // Byte-level indexing
        uint8_t& operator[](int index) const
        {
            return Data[index];
        }

        // Allows clean validity checks: if (buffer) { ... }
        operator bool() const
        {
            return (bool)Data;
        }
    };

    // RAII owning wrapper around Buffer.
    // Automatically frees memory when destroyed. Non-copyable to prevent double-free bugs.
    struct ScopedBuffer
    {
        ScopedBuffer(Buffer buffer)
            : m_Buffer(buffer) {}
        
        ScopedBuffer(uint64_t size)
            : m_Buffer(size) {}
        
        ~ScopedBuffer()
        {
            m_Buffer.Release();
        }

        // Prevent accidental copying (which would cause a double-free)
        ScopedBuffer(const ScopedBuffer&) = delete;
        ScopedBuffer& operator=(const ScopedBuffer&) = delete;

        // Allow moving ownership
        ScopedBuffer(ScopedBuffer&& other) noexcept
            : m_Buffer(other.m_Buffer)
        {
            other.m_Buffer.Data = nullptr;
            other.m_Buffer.Size = 0;
        }

        ScopedBuffer& operator=(ScopedBuffer&& other) noexcept
        {
            if (this != &other)
            {
                m_Buffer.Release();
                m_Buffer = other.m_Buffer;
                other.m_Buffer.Data = nullptr;
                other.m_Buffer.Size = 0;
            }
            return *this;
        }

        uint8_t* Data() { return m_Buffer.Data; }
        const uint8_t* Data() const { return m_Buffer.Data; }
        uint64_t Size() const { return m_Buffer.Size; }

        template<typename T>
        T* As() { return m_Buffer.As<T>(); }

        template<typename T>
        const T* As() const { return m_Buffer.As<T>(); }

        operator bool() const { return (bool)m_Buffer; }
    private:
        Buffer m_Buffer;
    };
}