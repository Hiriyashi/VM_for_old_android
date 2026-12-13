#include "runtime/gc.hpp"
#include "core/error.hpp"

#include <chrono>
#include <vector>

namespace vm {

std::size_t GarbageCollector::collect(Heap& heap, ObjectRegistry& registry, const VmState& state,
                                      const StackMapTable& stackMaps, std::size_t currentPc,
                                      const HandleTable& handles, const FrameStack& frames,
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

    // 1. Register roots from refMask (never liveRegisterMask directly)
    const std::uint64_t refMask = smIt->second.refMask;
    for (std::size_t i = 0; i < kRegisterCount; ++i) {
        if ((refMask & (1ULL << i)) != 0) {
            markRef(state.r(i));
        }
    }

    // 2. HandleTable roots
    for (std::int64_t ref : handles.roots()) {
        markRef(ref);
    }

    // 3. Frame local roots (if any)
    for (std::size_t f = 0; f < frames.depth(); ++f) {
        const Frame& frame = frames.frames()[f];
        (void)frame;
    }

    // 4. Interned strings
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
            registry.eraseFromLiveSet(hdr);
            heap.recordFree(hdr->size);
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
