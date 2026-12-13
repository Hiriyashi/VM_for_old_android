#pragma once

#include "core/isa.hpp"
#include "runtime/vm_state.hpp"

#include <cstdint>

namespace vm {

// Observer interface implemented by vm_tools::Tracer so vm_core does not depend on vm_tools.
class ITraceSink {
public:
    virtual ~ITraceSink() = default;
    virtual void trace(std::int64_t pc, const Instruction& instruction, const VmState& state) = 0;
    virtual void onHalt() {}
    virtual void onError(const std::string& errorMessage) { (void)errorMessage; }
};

} // namespace vm
