#include "tools/tracer.hpp"

namespace vm {

Tracer::Tracer(std::ostream& output) : output_(output) {}

void Tracer::trace(const Instruction& instruction, const VmState& state) {
    output_ << "line " << instruction.line << ": " << opcodeName(instruction.opcode)
            << " pc=" << state.pc << " r0=" << state.r(0) << '\n';
}

}
