#include "core/assembler.hpp"
#include "core/error.hpp"

#include <algorithm>
#include <cctype>

namespace vm {

namespace {

bool isRegister(const Operand& operand) {
    return operand.type == Operand::Type::Register && operand.value >= 0 &&
        static_cast<std::size_t>(operand.value) < kRegisterCount;
}

bool isMemory(const Operand& operand) {
    return operand.type == Operand::Type::Memory;
}

bool isRegisterName(const std::string& text) {
    if (text.size() < 2 || (text[0] != 'r' && text[0] != 'R')) {
        return false;
    }
    return std::all_of(text.begin() + 1, text.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
}

[[noreturn]] void throwAsmError(ErrorCode code, const std::string& message,
                                const Program& program, std::size_t line, std::size_t col = 0) {
    throw VmError(ErrorInfo{code, message, program.sourceFile, line, col, std::nullopt, {}, {}});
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
        case Opcode::Jump:
        case Opcode::JumpIfZero:
        case Opcode::JumpIfNotZero:
        case Opcode::JumpIfLess:
        case Opcode::JumpIfLessOrEqual:
        case Opcode::JumpIfGreater:
        case Opcode::JumpIfGreaterOrEqual:
        case Opcode::Call:
            validCount = count == 1;
            break;
        case Opcode::Mov:
        case Opcode::Cmp:
        case Opcode::Load:
        case Opcode::Store:
            validCount = count == 2;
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
        throwAsmError(ErrorCode::InvalidOperandCount,
                      "invalid operand count for " + opcodeName(instruction.opcode),
                      program, instruction.line, instruction.column);
    }

    switch (instruction.opcode) {
        case Opcode::Mov:
        case Opcode::Not:
        case Opcode::Input:
        case Opcode::Pop:
            if (!isRegister(instruction.operands[0])) {
                throwAsmError(ErrorCode::InvalidOperandType, "expected destination register",
                              program, instruction.line, instruction.operands[0].column);
            }
            break;
        case Opcode::Load:
            if (!isRegister(instruction.operands[0]) || !isMemory(instruction.operands[1])) {
                throwAsmError(ErrorCode::InvalidOperandType,
                              "LOAD expects a register and a memory operand",
                              program, instruction.line, instruction.column);
            }
            break;
        case Opcode::Store:
            if (!isMemory(instruction.operands[1])) {
                throwAsmError(ErrorCode::InvalidOperandType, "STORE expects a memory operand",
                              program, instruction.line, instruction.operands[1].column);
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
                throwAsmError(ErrorCode::InvalidOperandType, "expected destination register",
                              program, instruction.line, instruction.operands[0].column);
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
            throwAsmError(ErrorCode::UnknownLabelOrSymbol,
                          "unknown or invalid control-flow label '" + target.text + "'",
                          program, instruction.line, target.column);
        }
    }
}

void validateProgram(Program& program) {
    for (const auto& [label, address] : program.labels) {
        (void)address;
        if (program.symbols.count(label)) {
            throwAsmError(ErrorCode::DuplicateSymbol,
                          "label conflicts with constant: " + label, program, 0);
        }
    }
    if (program.instructions.empty()) {
        throwAsmError(ErrorCode::EmptyProgram, "program contains no instructions", program, 0);
    }
    for (const Instruction& instruction : program.instructions) {
        validateInstruction(instruction, program);
        for (const Operand& operand : instruction.operands) {
            if (operand.type == Operand::Type::Register &&
                (operand.value < 0 || static_cast<std::size_t>(operand.value) >= kRegisterCount)) {
                throwAsmError(ErrorCode::RegisterOutOfRange, "register index out of range",
                              program, instruction.line, operand.column);
            }
            if (operand.type == Operand::Type::Label &&
                !program.labels.count(operand.text) && !program.symbols.count(operand.text)) {
                throwAsmError(ErrorCode::UnknownLabelOrSymbol,
                              "unknown label or constant '" + operand.text + "'",
                              program, instruction.line, operand.column);
            }
            if (operand.type == Operand::Type::Memory && !operand.text.empty()) {
                if (isRegisterName(operand.text)) {
                    try {
                        std::size_t parsed = 0;
                        const std::int64_t index = std::stoll(operand.text.substr(1), &parsed);
                        if (parsed != operand.text.size() - 1 || index < 0 ||
                            static_cast<std::size_t>(index) >= kRegisterCount) {
                            throwAsmError(ErrorCode::RegisterOutOfRange,
                                          "register memory index out of range: " + operand.text,
                                          program, instruction.line, operand.column);
                        }
                    } catch (const VmError&) {
                        throw;
                    } catch (const std::exception&) {
                        throwAsmError(ErrorCode::RegisterOutOfRange,
                                      "invalid register memory address: " + operand.text,
                                      program, instruction.line, operand.column);
                    }
                } else if (!program.symbols.count(operand.text)) {
                    throwAsmError(ErrorCode::UnknownLabelOrSymbol,
                                  "unknown memory constant '" + operand.text + "'",
                                  program, instruction.line, operand.column);
                }
            }
        }
    }
    if (!program.entryLabel.empty()) {
        auto entry = program.labels.find(program.entryLabel);
        if (entry == program.labels.end() || entry->second >= program.instructions.size()) {
            throwAsmError(ErrorCode::UnknownLabelOrSymbol,
                          "unknown or invalid entry label: " + program.entryLabel, program, 0);
        }
        program.entry = entry->second;
    } else {
        program.entry = 0;
    }
}

} // namespace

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

} // namespace vm
