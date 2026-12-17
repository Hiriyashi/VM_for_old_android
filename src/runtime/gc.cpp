#include "runtime/gc.hpp"
#include "core/error.hpp"

#include <chrono>
#include <vector>

namespace vm {

std::size_t GarbageCollector::collect(Heap& heap, ObjectRegistry& registry, const VmState& state,
                                      const StackMapTable& stackMaps, std::size_t currentPc,
                                      const HandleTable& handles, const FrameStack& frames,
                                      const Stack& dataStack,
                                      IProfileHook* profiler) {
    auto smIt = stackMaps.find(currentPc);
    if (smIt == stackMaps.end()) {
        throw VmError(ErrorCode::MissingStackMap,
                      "missing stack map at GC safepoint pc=" + std::to_string(currentPc));
    }

    const auto start = std::chrono::steady_clock::now();
    std::vector<ObjectHeader*> worklist;

    auto markRef = [&](std::int64_t ref) {
        if (!registry.isLiveObject(ref)) return;
        ObjectHeader* hdr = registry.asObject(ref);
        if (!hdr->marked) {
            hdr->marked = true;
            worklist.push_back(hdr);
        }
    };

    // Stack maps are conservative today; checking each value against the live
    // object set avoids losing roots when a value-flow path is ambiguous.
    for (std::size_t i = 0; i < kRegisterCount; ++i) {
        markRef(state.r(i));
    }

    // 2. Data stack and activation-frame locals
    for (const std::int64_t value : dataStack.values()) markRef(value);
    for (const std::int64_t value : frames.localValues()) markRef(value);

    // 3. HandleTable roots
    for (std::int64_t ref : handles.roots()) {
        markRef(ref);
    }

    // 4. Interned strings are pinned for the lifetime of the registry.
    for (const auto& [text, hdr] : registry.internedStrings()) {
        (void)text;
        if (hdr != nullptr && !hdr->marked) {
            hdr->marked = true;
            worklist.push_back(hdr);
        }
    }

    // 5. Mark transitive object graph
    while (!worklist.empty()) {
        ObjectHeader* hdr = worklist.back();
        worklist.pop_back();
        if (hdr->kind == ObjKind::Instance || hdr->kind == ObjKind::Array) {
            const std::int64_t* slots = hdr->slots();
            for (std::size_t i = 0; i < hdr->length; ++i) {
                markRef(slots[i]);
            }
        }
    }

    // 6. Sweep unmarked objects
    std::vector<ObjectHeader*> survivors;
    auto& objs = registry.objects();
    survivors.reserve(objs.size());
    std::size_t freedCount = 0;
    std::size_t freedBytes = 0;

    for (ObjectHeader* hdr : objs) {
        if (hdr->marked) {
            hdr->marked = false;
            survivors.push_back(hdr);
        } else {
            heap.recordFree(hdr, hdr->size);
            registry.eraseFromLiveSet(hdr);
            ++freedCount;
            freedBytes += hdr->size;
        }
    }
    objs = std::move(survivors);

    const auto end = std::chrono::steady_clock::now();
    const auto pauseNs = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());

    ++stats_.collections;
    stats_.reclaimedObjects += freedCount;
    stats_.reclaimedBytes += freedBytes;
    stats_.totalPauseNs += pauseNs;

    if (profiler != nullptr) {
        profiler->onGcPause(pauseNs);
    }
    return freedCount;
}

} // namespace vm
