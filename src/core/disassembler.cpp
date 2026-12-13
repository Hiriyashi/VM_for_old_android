#include "core/disassembler.hpp"

#include <algorithm>
#include <sstream>
#include <utility>
#include <vector>

namespace vm {

namespace {

std::string formatOperand(const Operand& operand) {
    switch (operand.type) {
        case Operand::Type::Register:
            return "r" + std::to_string(operand.value);
        case Operand::Type::Immediate:
            return std::to_string(operand.value);
        case Operand::Type::Label:
        case Operand::Type::Symbol:
            return operand.text;
        case Operand::Type::Memory:
            return "[" + (operand.text.empty() ? std::to_string(operand.value) : operand.text) + "]";
    }
    return {};
}

}

std::string Disassembler::formatInstruction(const Instruction& instruction) {
    std::ostringstream result;
    result << opcodeName(instruction.opcode);
    for (std::size_t i = 0; i < instruction.operands.size(); ++i) {
        result << (i == 0 ? " " : ", ") << formatOperand(instruction.operands[i]);
    }
    return result.str();
}

std::string Disassembler::disassemble(const Program& program) {
    std::ostringstream result;
    if (!program.entryLabel.empty()) result << ".entry " << program.entryLabel << '\n';

    std::vector<std::pair<std::string, std::int64_t>> symbols(program.symbols.begin(),
                                                              program.symbols.end());
    std::sort(symbols.begin(), symbols.end());
    for (const auto& [name, value] : symbols) {
        result << ".word " << name << ' ' << value << '\n';
    }
    if (!symbols.empty()) result << '\n';

    std::vector<std::vector<std::string>> labels(program.instructions.size() + 1);
    for (const auto& [name, address] : program.labels) {
        if (address < labels.size()) labels[address].push_back(name);
    }
    for (auto& names : labels) std::sort(names.begin(), names.end());

    for (std::size_t i = 0; i < program.instructions.size(); ++i) {
        for (const std::string& name : labels[i]) result << name << ":\n";
        result << "    " << formatInstruction(program.instructions[i]) << '\n';
    }
    for (const std::string& name : labels.back()) result << name << ":\n";
    return result.str();
}

}
