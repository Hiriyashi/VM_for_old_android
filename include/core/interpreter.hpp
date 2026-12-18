#pragma once

#include "core/debug_hook.hpp"
#include "core/loader.hpp"
#include "core/profile_hook.hpp"
#include "core/trace_sink.hpp"
#include "runtime/frame.hpp"
#include "runtime/gc.hpp"
#include "runtime/heap.hpp"
#include "runtime/object_model.hpp"
#include "runtime/stack.hpp"
#include "runtime/vm_state.hpp"

#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace vm {

struct CallFrame {
    std::int64_t returnPc = 0;
    std::string functionName;
};

class Interpreter {
public:
    static constexpr std::size_t kMaxCallDepth = 4096;

    Interpreter(VmState& state, std::istream& input = std::cin, std::ostream& output = std::cout,
                ITraceSink* tracer = nullptr, IDebugHook* debugger = nullptr,
                IProfileHook* profiler = nullptr);
    void run(Program& program);
    [[nodiscard]] const FrameStack& frames() const noexcept { return frames_; }
    [[nodiscard]] const Stack& dataStack() const noexcept { return stack_; }
    [[nodiscard]] const Heap& heap() const noexcept { return heap_; }
    [[nodiscard]] const ObjectRegistry& objects() const noexcept { return objects_; }
    [[nodiscard]] const GarbageCollector& gc() const noexcept { return gc_; }
    [[nodiscard]] HandleTable& handles() noexcept { return handles_; }

    void setGcAtPc(std::optional<std::int64_t> pc) noexcept { gcAtPc_ = pc; }
    void setGcAfterSteps(std::optional<std::size_t> steps) noexcept { gcAfterSteps_ = steps; }
    void setAutoGc(bool enabled) noexcept { autoGc_ = enabled; }
private:
    VmState& state_;
    Stack stack_;
    FrameStack frames_;
    Heap heap_;
    HandleTable handles_;
    ObjectRegistry objects_;
    GarbageCollector gc_;
    std::optional<std::int64_t> gcAtPc_;
    std::optional<std::size_t> gcAfterSteps_;
    bool autoGc_ = true;
    std::istream& input_;
    std::ostream& output_;
    ITraceSink* tracer_;
    IDebugHook* debugger_;
    IProfileHook* profiler_;
    std::size_t steps_ = 0;
    std::vector<CallFrame> callStack_;

    std::int64_t value(const Operand& operand, const Program& program) const;
    std::size_t memoryAddress(const Operand& operand, const Program& program) const;
    std::size_t registerIndex(const Operand& operand) const;
    void expect(const Instruction& instruction, std::size_t count) const;
    std::vector<std::string> buildCallStackNames(const Program& program, std::int64_t currentPc) const;
};

}
