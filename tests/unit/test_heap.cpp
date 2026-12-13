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

    return 0;
}
