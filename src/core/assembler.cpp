#include "core/assembler.hpp"

#include <stdexcept>

namespace vm {

namespace {

bool isRegister(const Operand& operand) {
    return operand.type == Operand::Type::Register && operand.value >= 0 &&
        static_cast<std::size_t>(operand.value) < kRegisterCount;
}

bool isMemory(const Operand& operand) {
    return operand.type == Operand::Type::Memory;
}

void validateInstruction(const Instruction& instruction, const Program& program) {
    const std::size_t count = instruction.operands.size();
    bool validCount = false;
    switch (instruction.opcode) {
        case Opcode::Nop:
        case Opcode::Halt:
        case Opcode::Ret:
            validCount = count == 0;
            break;
        case Opcode::Not:
        case Opcode::Input:
        case Opcode::Print:
        case Opcode::Push:
        case Opcode::Pop:
            validCount = count == 1;
            break;
        case Opcode::Mov:
        case Opcode::Cmp:
        case Opcode::Jump:
        case Opcode::JumpIfZero:
        case Opcode::JumpIfNotZero:
        case Opcode::JumpIfLess:
        case Opcode::JumpIfLessOrEqual:
        case Opcode::JumpIfGreater:
        case Opcode::JumpIfGreaterOrEqual:
        case Opcode::Call:
        case Opcode::Load:
        case Opcode::Store:
            validCount = count == 1 || count == 2;
            if (instruction.opcode == Opcode::Mov || instruction.opcode == Opcode::Cmp ||
                instruction.opcode == Opcode::Load || instruction.opcode == Opcode::Store) {
                validCount = count == 2;
            }
            if (instruction.opcode == Opcode::Jump || instruction.opcode == Opcode::JumpIfZero ||
                instruction.opcode == Opcode::JumpIfNotZero || instruction.opcode == Opcode::JumpIfLess ||
                instruction.opcode == Opcode::JumpIfLessOrEqual ||
                instruction.opcode == Opcode::JumpIfGreater ||
                instruction.opcode == Opcode::JumpIfGreaterOrEqual ||
                instruction.opcode == Opcode::Call) {
                validCount = count == 1;
            }
            break;
        case Opcode::Add:
        case Opcode::Sub:
        case Opcode::Mul:
        case Opcode::Div:
        case Opcode::Mod:
        case Opcode::And:
        case Opcode::Or:
        case Opcode::Xor:
            validCount = count == 2 || count == 3;
            break;
    }
    if (!validCount) {
        throw std::runtime_error("invalid operand count for " + opcodeName(instruction.opcode) +
                                 " at line " + std::to_string(instruction.line));
    }

    switch (instruction.opcode) {
        case Opcode::Mov:
        case Opcode::Not:
        case Opcode::Input:
        case Opcode::Pop:
            if (!isRegister(instruction.operands[0])) {
                throw std::runtime_error("expected destination register at line " +
                                         std::to_string(instruction.line));
            }
            break;
        case Opcode::Load:
            if (!isRegister(instruction.operands[0]) || !isMemory(instruction.operands[1])) {
                throw std::runtime_error("LOAD expects a register and a memory operand at line " +
                                         std::to_string(instruction.line));
            }
            break;
        case Opcode::Store:
            if (!isMemory(instruction.operands[1])) {
                throw std::runtime_error("STORE expects a memory operand at line " +
                                         std::to_string(instruction.line));
            }
            break;
        case Opcode::Add:
        case Opcode::Sub:
        case Opcode::Mul:
        case Opcode::Div:
        case Opcode::Mod:
        case Opcode::And:
        case Opcode::Or:
        case Opcode::Xor:
            if (!isRegister(instruction.operands[0])) {
                throw std::runtime_error("expected destination register at line " +
                                         std::to_string(instruction.line));
            }
            break;
        default:
            break;
    }

    const bool isBranch = instruction.opcode == Opcode::Jump ||
        instruction.opcode == Opcode::JumpIfZero || instruction.opcode == Opcode::JumpIfNotZero ||
        instruction.opcode == Opcode::JumpIfLess || instruction.opcode == Opcode::JumpIfLessOrEqual ||
        instruction.opcode == Opcode::JumpIfGreater ||
        instruction.opcode == Opcode::JumpIfGreaterOrEqual || instruction.opcode == Opcode::Call;
    if (isBranch) {
        const Operand& target = instruction.operands.front();
        auto label = program.labels.find(target.text);
        if (target.type != Operand::Type::Label || label == program.labels.end() ||
            label->second >= program.instructions.size()) {
            throw std::runtime_error("unknown or invalid control-flow label at line " +
                                     std::to_string(instruction.line));
        }
    }
}

void validateProgram(const Program& program) {
    for (const auto& [label, address] : program.labels) {
        (void)address;
        if (program.symbols.count(label)) {
            throw std::runtime_error("label conflicts with constant: " + label);
        }
    }
    for (const Instruction& instruction : program.instructions) {
        validateInstruction(instruction, program);
        for (const Operand& operand : instruction.operands) {
            if (operand.type == Operand::Type::Register &&
                (operand.value < 0 || static_cast<std::size_t>(operand.value) >= kRegisterCount)) {
                throw std::runtime_error("register index out of range at line " +
                                         std::to_string(instruction.line));
            }
            if (operand.type == Operand::Type::Label &&
                !program.labels.count(operand.text) && !program.symbols.count(operand.text)) {
                throw std::runtime_error("unknown label or constant '" + operand.text +
                                         "' at line " + std::to_string(instruction.line));
            }
            if (operand.type == Operand::Type::Memory && !operand.text.empty()) {
                if (operand.text[0] == 'r' || operand.text[0] == 'R') {
                    try {
                        std::size_t parsed = 0;
                        const std::int64_t index = std::stoll(operand.text.substr(1), &parsed);
                        if (parsed != operand.text.size() - 1 || index < 0 ||
                            static_cast<std::size_t>(index) >= kRegisterCount) {
                            throw std::runtime_error("invalid register memory address");
                        }
                    } catch (const std::exception&) {
                        throw std::runtime_error("invalid register memory address at line " +
                                                 std::to_string(instruction.line));
                    }
                } else if (!program.symbols.count(operand.text)) {
                    throw std::runtime_error("unknown memory constant '" + operand.text +
                                             "' at line " + std::to_string(instruction.line));
                }
            }
        }
    }
    if (!program.entryLabel.empty()) {
        auto entry = program.labels.find(program.entryLabel);
        if (entry == program.labels.end() || entry->second >= program.instructions.size()) {
            throw std::runtime_error("unknown or invalid entry label: " + program.entryLabel);
        }
    }
}

}

Program Assembler::assembleFile(const std::string& path) {
    Program program = Loader::loadFromFile(path);
    validateProgram(program);
    return program;
}

Program Assembler::assembleText(const std::string& text) {
    Program program = Loader::parseText(text);
    validateProgram(program);
    return program;
}

}
