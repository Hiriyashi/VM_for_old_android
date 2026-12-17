#include "runtime/heap.hpp"
#include "core/error.hpp"

#include <algorithm>
#include <cstdlib>
#include <limits>

#ifdef __ANDROID__
#include <sys/mman.h>
#endif

namespace vm {

std::size_t HandleTable::createHandle(std::int64_t objRef) {
    for (std::size_t i = 0; i < slots_.size(); ++i) {
        if (!slots_[i].active) {
            slots_[i] = Slot{objRef, true};
            return i;
        }
    }
    slots_.push_back(Slot{objRef, true});
    return slots_.size() - 1;
}

void HandleTable::releaseHandle(std::size_t handleId) {
    if (handleId < slots_.size()) {
        slots_[handleId].active = false;
        slots_[handleId].ref = 0;
    }
}

std::int64_t HandleTable::get(std::size_t handleId) const {
    if (handleId >= slots_.size() || !slots_[handleId].active) {
        return 0;
    }
    return slots_[handleId].ref;
}

void HandleTable::set(std::size_t handleId, std::int64_t objRef) {
    if (handleId < slots_.size() && slots_[handleId].active) {
        slots_[handleId].ref = objRef;
    }
}

void HandleTable::clear() noexcept {
    slots_.clear();
}

std::vector<std::int64_t> HandleTable::roots() const {
    std::vector<std::int64_t> out;
    for (const auto& s : slots_) {
        if (s.active && s.ref != 0) {
            out.push_back(s.ref);
        }
    }
    return out;
}

Heap::Heap(std::size_t capacityBytes) : capacity_(capacityBytes) {
    if (capacity_ == 0) {
        return;
    }
#ifdef __ANDROID__
    void* mem = ::mmap(nullptr, capacity_, PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) {
        throw VmError(ErrorCode::OutOfMemory, "mmap failed for heap arena");
    }
    arena_ = static_cast<std::uint8_t*>(mem);
    mapped_ = true;
#else
    arena_ = static_cast<std::uint8_t*>(std::malloc(capacity_));
    if (arena_ == nullptr) {
        throw VmError(ErrorCode::OutOfMemory, "malloc failed for heap arena");
    }
    mapped_ = false;
#endif
}

Heap::~Heap() {
    if (arena_ != nullptr) {
#ifdef __ANDROID__
        if (mapped_) {
            ::munmap(arena_, capacity_);
            arena_ = nullptr;
            return;
        }
#endif
        (void)mapped_;
        std::free(arena_);
        arena_ = nullptr;
    }
}

void* Heap::allocate(std::size_t size, std::size_t alignment) {
    if (size == 0) {
        throw VmError(ErrorCode::InvalidOperand, "heap allocation size must be positive");
    }
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        alignment = 8;
    }
    for (std::size_t i = 0; i < freeBlocks_.size(); ++i) {
        const FreeBlock block = freeBlocks_[i];
        if (block.offset > std::numeric_limits<std::size_t>::max() - (alignment - 1)) continue;
        const std::size_t aligned = (block.offset + alignment - 1) & ~(alignment - 1);
        if (aligned < block.offset || aligned > block.offset + block.size ||
            size > block.offset + block.size - aligned) {
            continue;
        }

        std::vector<FreeBlock> updated = freeBlocks_;
        updated.erase(updated.begin() + static_cast<std::ptrdiff_t>(i));
        if (aligned > block.offset) {
            updated.push_back({block.offset, aligned - block.offset});
        }
        const std::size_t allocationEnd = aligned + size;
        const std::size_t blockEnd = block.offset + block.size;
        if (allocationEnd < blockEnd) {
            updated.push_back({allocationEnd, blockEnd - allocationEnd});
        }
        freeBlocks_.swap(updated);
        used_ += size;
        peak_ = std::max(peak_, used_);
        ++objectCount_;
        return arena_ + aligned;
    }

    if (cursor_ > std::numeric_limits<std::size_t>::max() - (alignment - 1)) {
        throw VmError(ErrorCode::OutOfMemory, "heap alignment overflow");
    }
    const std::size_t aligned = (cursor_ + alignment - 1) & ~(alignment - 1);
    if (size > capacity_ || aligned > capacity_ - size) {
        throw VmError(ErrorCode::OutOfMemory,
                      "heap out of memory (requested=" + std::to_string(size) +
                      ", free=" + std::to_string(capacity_ - used_) + ")");
    }
    void* ptr = arena_ + aligned;
    cursor_ = aligned + size;
    used_ += size;
    peak_ = std::max(peak_, used_);
    ++objectCount_;
    return ptr;
}

void Heap::recordFree(const void* ptr, std::size_t size) {
    if (arena_ == nullptr || ptr == nullptr || size == 0) return;
    const auto address = reinterpret_cast<std::uintptr_t>(ptr);
    const auto base = reinterpret_cast<std::uintptr_t>(arena_);
    if (address < base || address - base > cursor_ || size > cursor_ - (address - base)) return;

    const std::size_t offset = static_cast<std::size_t>(address - base);
    for (const FreeBlock& block : freeBlocks_) {
        if (offset < block.offset + block.size && block.offset < offset + size) return;
    }
    std::vector<FreeBlock> updated = freeBlocks_;
    updated.push_back({offset, size});
    std::sort(updated.begin(), updated.end(),
              [](const FreeBlock& left, const FreeBlock& right) {
                  return left.offset < right.offset;
              });
    for (std::size_t i = 1; i < updated.size();) {
        FreeBlock& previous = updated[i - 1];
        const FreeBlock current = updated[i];
        if (previous.offset + previous.size >= current.offset) {
            const std::size_t end = std::max(previous.offset + previous.size,
                                             current.offset + current.size);
            previous.size = end - previous.offset;
            updated.erase(updated.begin() + static_cast<std::ptrdiff_t>(i));
        } else {
            ++i;
        }
    }
    freeBlocks_.swap(updated);
    if (used_ >= size) {
        used_ -= size;
    } else {
        used_ = 0;
    }
    if (objectCount_ > 0) --objectCount_;
}

void Heap::reset() noexcept {
    cursor_ = 0;
    freeBlocks_.clear();
    used_ = 0;
    peak_ = 0;
    objectCount_ = 0;
}

HeapStats Heap::stats() const noexcept {
    return HeapStats{
        capacity_,
        used_,
        capacity_ >= used_ ? capacity_ - used_ : 0,
        peak_,
        objectCount_
    };
}

bool Heap::contains(const void* ptr) const noexcept {
    if (arena_ == nullptr || ptr == nullptr) return false;
    const auto addr = reinterpret_cast<std::uintptr_t>(ptr);
    const auto base = reinterpret_cast<std::uintptr_t>(arena_);
    return addr >= base && addr < base + capacity_;
}

} // namespace vm
