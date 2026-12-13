#include "tools/tracer.hpp"
#include "core/disassembler.hpp"

#include <iomanip>

namespace vm {

Tracer::Tracer(std::ostream& output) : output_(output) {}

void Tracer::trace(std::int64_t pc, const Instruction& instruction, const VmState& state) {
    output_ << std::setw(4) << std::setfill('0') << pc << std::setfill(' ')
            << " line " << instruction.line << ": "
            << Disassembler::formatInstruction(instruction) << " |";
    for (std::size_t i = 0; i < kRegisterCount; ++i) {
        output_ << " r" << i << '=' << state.r(i);
    }
    output_ << " Z=" << state.zero << " N=" << state.negative << '\n';
}

}
