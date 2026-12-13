#include "tools/tracer.hpp"
#include "core/disassembler.hpp"

#include <algorithm>
#include <iomanip>

namespace vm {

Tracer::Tracer(std::ostream& output, std::size_t capacity)
    : output_(output), capacity_(std::max<std::size_t>(1, capacity)), buffer_(capacity_) {}

void Tracer::trace(std::int64_t pc, const Instruction& instruction, const VmState& state) {
    TraceEntry& entry = buffer_[head_];
    entry.pc = pc;
    entry.line = instruction.line;
    entry.opcode = instruction.opcode;
    entry.formattedInstruction = Disassembler::formatInstruction(instruction);
    entry.registers = state.registers;
    entry.touchedMask = 0;
    for (const Operand& op : instruction.operands) {
        if (op.type == Operand::Type::Register && op.value >= 0 &&
            static_cast<std::size_t>(op.value) < kRegisterCount) {
            entry.touchedMask |= static_cast<std::uint16_t>(1u << static_cast<unsigned>(op.value));
        }
    }
    entry.zero = state.zero;
    entry.negative = state.negative;

    head_ = (head_ + 1) % capacity_;
    if (count_ < capacity_) {
        ++count_;
    }
}

std::vector<TraceEntry> Tracer::entries() const {
    std::vector<TraceEntry> result;
    result.reserve(count_);
    const std::size_t start = (count_ == capacity_) ? head_ : 0;
    for (std::size_t i = 0; i < count_; ++i) {
        result.push_back(buffer_[(start + i) % capacity_]);
    }
    return result;
}

void Tracer::clear() noexcept {
    head_ = 0;
    count_ = 0;
}

void Tracer::dump(std::ostream& out) const {
    const std::size_t start = (count_ == capacity_) ? head_ : 0;
    for (std::size_t i = 0; i < count_; ++i) {
        const TraceEntry& e = buffer_[(start + i) % capacity_];
        out << std::setw(4) << std::setfill('0') << e.pc << std::setfill(' ')
            << " line " << e.line << ": " << e.formattedInstruction << " |";
        for (std::size_t r = 0; r < kRegisterCount; ++r) {
            out << " r" << r << '=' << e.registers[r];
        }
        out << " Z=" << e.zero << " N=" << e.negative << '\n';
    }
}

void Tracer::onHalt() {
    dump(output_);
}

void Tracer::onError(const std::string& errorMessage) {
    dump(output_);
    output_ << "TRACE ERROR: " << errorMessage << '\n';
}

} // namespace vm
