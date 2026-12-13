#include "runtime/heap.hpp"
#include "core/error.hpp"

#include <algorithm>
#include <cstdlib>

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
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        alignment = 8;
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

void Heap::recordFree(std::size_t size) noexcept {
    if (used_ >= size) {
        used_ -= size;
    } else {
        used_ = 0;
    }
    if (objectCount_ > 0) {
        --objectCount_;
    }
}

void Heap::reset() noexcept {
    cursor_ = 0;
    used_ = 0;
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
