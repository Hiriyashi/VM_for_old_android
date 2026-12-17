#pragma once

#include "core/debug_hook.hpp"
#include "tools/tracer.hpp"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace vm {

struct Breakpoint {
    std::size_t id = 0;
    enum class Kind { Label, Pc, Line };
    Kind kind = Kind::Pc;
    std::string label;
    std::size_t value = 0;
};

class Debugger : public IDebugHook {
public:
    Debugger(std::istream& cmdIn, std::ostream& cmdOut, bool interactive = true,
             Tracer* tracer = nullptr);

    bool beforeInstruction(std::int64_t pc, const Instruction& inst, const Program& prog,
                           const VmState& state, const FrameStack& frames,
                           const HeapStats& heapStats,
                           const std::vector<CallFrame>& callStack) override;
    void onError(const VmError& err) override;
    void onHalt() override;

private:
    enum class RunMode { StepInto, StepOver, StepOut, Continue };

    std::istream& cmdIn_;
    std::ostream& cmdOut_;
    bool interactive_;
    Tracer* tracer_;
    RunMode mode_ = RunMode::StepInto;
    std::size_t targetDepth_ = 0;
    std::size_t nextBpId_ = 1;
    std::vector<Breakpoint> breakpoints_;

    bool hitsBreakpoint(std::int64_t pc, const Instruction& inst, const Program& prog) const;
    bool runCommandLoop(std::int64_t pc, const Instruction& inst, const Program& prog,
                        const VmState& state, const FrameStack& frames,
                        const HeapStats& heapStats,
                        const std::vector<CallFrame>& callStack);
};

} // namespace vm
