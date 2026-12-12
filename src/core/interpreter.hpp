#pragma once

#include "core/loader.hpp"
#include "runtime/stack.hpp"
#include "runtime/vm_state.hpp"

#include <iostream>
#include <string>

namespace vm {

class Interpreter {
public:
    Interpreter(VmState& state, std::istream& input = std::cin, std::ostream& output = std::cout);
    void run(Program& program);
private:
    VmState& state_;
    Stack stack_;
    std::istream& input_;
    std::ostream& output_;
    std::size_t steps_ = 0;

    std::int64_t value(const Operand& operand, const Program& program) const;
    std::size_t memoryAddress(const Operand& operand, const Program& program) const;
    std::size_t registerIndex(const Operand& operand) const;
    void expect(const Instruction& instruction, std::size_t count) const;
};

}
