#pragma once

#include "core/error.hpp"
#include "core/loader.hpp"
#include "runtime/frame.hpp"
#include "runtime/heap.hpp"
#include "runtime/vm_state.hpp"

#include <cstdint>
#include <vector>

namespace vm {

struct CallFrame;

class IDebugHook {
public:
    virtual ~IDebugHook() = default;
    virtual bool beforeInstruction(std::int64_t pc, const Instruction& inst, const Program& prog,
                                   const VmState& state, const FrameStack& frames,
                                   const HeapStats& heapStats,
                                   const std::vector<CallFrame>& callStack) = 0;
    virtual void onError(const VmError& err) = 0;
    virtual void onHalt() = 0;
};

} // namespace vm
