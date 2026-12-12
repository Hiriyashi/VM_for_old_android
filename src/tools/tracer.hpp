#pragma once

#include "core/isa.hpp"
#include "runtime/vm_state.hpp"

#include <iostream>

namespace vm {

class Tracer {
public:
    explicit Tracer(std::ostream& output = std::cerr);
    void trace(const Instruction& instruction, const VmState& state);
private:
    std::ostream& output_;
};

}
