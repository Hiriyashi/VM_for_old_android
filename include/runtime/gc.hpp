#pragma once

#include "core/loader.hpp"
#include "core/profile_hook.hpp"
#include "runtime/frame.hpp"
#include "runtime/heap.hpp"
#include "runtime/object_model.hpp"
#include "runtime/stack.hpp"
#include "runtime/vm_state.hpp"

#include <cstddef>
#include <cstdint>

namespace vm {

struct GcStats {
    std::size_t collections = 0;
    std::size_t reclaimedObjects = 0;
    std::size_t reclaimedBytes = 0;
    std::uint64_t totalPauseNs = 0;
};

class GarbageCollector {
public:
    // Write-barrier hook for future generational/moving GC (no-op for mark-sweep).
    static void writeBarrier(ObjectHeader* /*obj*/, std::int64_t /*val*/) noexcept {}

    std::size_t collect(Heap& heap, ObjectRegistry& registry, const VmState& state,
                        const StackMapTable& stackMaps, std::size_t currentPc,
                        const HandleTable& handles, const FrameStack& frames,
                        const Stack& dataStack,
                        IProfileHook* profiler = nullptr);

    [[nodiscard]] const GcStats& stats() const noexcept { return stats_; }

private:
    GcStats stats_;
};

} // namespace vm
