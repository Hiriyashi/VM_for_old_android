#include "core/error.hpp"
#include "runtime/heap.hpp"

#include <cassert>
#include <cstdint>

int main() {
    // 1. Allocation, alignment, accounting
    {
        vm::Heap heap(256);
        void* p1 = heap.allocate(16, 8);
        assert(p1 != nullptr);
        assert(reinterpret_cast<std::uintptr_t>(p1) % 8 == 0);
        assert(heap.contains(p1));
        assert(heap.stats().usedBytes == 16);
        assert(heap.stats().objectCount == 1);

        void* p2 = heap.allocate(32, 16);
        assert(reinterpret_cast<std::uintptr_t>(p2) % 16 == 0);
        assert(heap.stats().objectCount == 2);
        assert(heap.stats().peakBytes >= 48);
    }

    // 2. OOM returns structured ErrorCode::OutOfMemory
    {
        vm::Heap heap(64);
        bool oom = false;
        try {
            (void)heap.allocate(128, 8);
        } catch (const vm::VmError& err) {
            oom = (err.code() == vm::ErrorCode::OutOfMemory);
        }
        assert(oom);
    }

    // 3. HandleTable lifetime
    {
        vm::HandleTable ht;
        std::size_t h1 = ht.createHandle(111);
        std::size_t h2 = ht.createHandle(222);
        assert(ht.get(h1) == 111);
        assert(ht.get(h2) == 222);
        assert(ht.roots().size() == 2);
        ht.releaseHandle(h1);
        assert(ht.get(h1) == 0);
        assert(ht.roots().size() == 1);
    }

    // 4. Freed storage is reusable and accounting remains consistent.
    {
        vm::Heap heap(128);
        void* first = heap.allocate(32, 8);
        (void)heap.allocate(24, 8);
        heap.recordFree(first, 32);
        heap.recordFree(first, 32);
        assert(heap.stats().usedBytes == 24);
        assert(heap.stats().objectCount == 1);
        void* reused = heap.allocate(16, 8);
        assert(reused == first);
        assert(heap.stats().usedBytes == 40);
        assert(heap.stats().objectCount == 2);
    }

    // 5. Zero-sized allocation is rejected instead of returning an invalid arena pointer.
    {
        vm::Heap heap(0);
        bool rejected = false;
        try {
            (void)heap.allocate(0);
        } catch (const vm::VmError& error) {
            rejected = error.code() == vm::ErrorCode::InvalidOperand;
        }
        assert(rejected);
    }

    return 0;
}
