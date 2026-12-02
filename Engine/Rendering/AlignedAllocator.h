#pragma once

#include <cstddef>
#include <new>

// Allocator that starts every buffer on an ALIGNMENT-byte boundary, such as a cache line.
template <typename T, std::size_t ALIGNMENT>
struct AlignedAllocator
{
    using value_type = T;

    template <typename U>
    struct rebind
    {
        using other = AlignedAllocator<U, ALIGNMENT>;
    };

    // Creates an allocator, which holds no state.
    AlignedAllocator() = default;

    // Creates an allocator for T from one for another type.
    template <typename U>
    AlignedAllocator(const AlignedAllocator<U, ALIGNMENT>&) noexcept
    {
    }

    // Allocates room for count elements on the alignment boundary.
    T* allocate(std::size_t count)
    {
        return static_cast<T*>(::operator new(count * sizeof(T), std::align_val_t{ ALIGNMENT }));
    }

    // Releases memory obtained from allocate.
    void deallocate(T* pointer, std::size_t) noexcept
    {
        ::operator delete(pointer, std::align_val_t{ ALIGNMENT });
    }

    // Returns true, since any two of these allocators can free each other's memory.
    template <typename U>
    bool operator==(const AlignedAllocator<U, ALIGNMENT>&) const noexcept
    {
        return true;
    }

    // Returns false, since any two of these allocators can free each other's memory.
    template <typename U>
    bool operator!=(const AlignedAllocator<U, ALIGNMENT>&) const noexcept
    {
        return false;
    }
};
