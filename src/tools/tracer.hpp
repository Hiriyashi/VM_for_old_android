#pragma once

#include "core/isa.hpp"
#include "runtime/vm_state.hpp"

#include <iostream>
#include <cstddef>

namespace vm {

class Tracer {
public:
    explicit Tracer(std::ostream& output = std::cerr);
    void trace(std::int64_t pc, const Instruction& instruction, const VmState& state);
private:
    std::ostream& output_;
};

}
