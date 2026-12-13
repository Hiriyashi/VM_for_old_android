#include "core/interpreter.hpp"
#include "tools/tracer.hpp"

#include <limits>
#include <stdexcept>

namespace vm {

namespace {

std::int64_t checkedAdd(std::int64_t left, std::int64_t right) {
    if ((right > 0 && left > std::numeric_limits<std::int64_t>::max() - right) ||
        (right < 0 && left < std::numeric_limits<std::int64_t>::min() - right)) {
        throw std::runtime_error("integer overflow");
    }
    return left + right;
}

std::int64_t checkedSub(std::int64_t left, std::int64_t right) {
    if ((right < 0 && left > std::numeric_limits<std::int64_t>::max() + right) ||
        (right > 0 && left < std::numeric_limits<std::int64_t>::min() + right)) {
        throw std::runtime_error("integer overflow");
    }
    return left - right;
}

std::int64_t checkedMul(std::int64_t left, std::int64_t right) {
    const auto minimum = std::numeric_limits<std::int64_t>::min();
    const auto maximum = std::numeric_limits<std::int64_t>::max();
    if (left == 0 || right == 0) return 0;
    if ((left == -1 && right == minimum) || (right == -1 && left == minimum)) {
        throw std::runtime_error("integer overflow");
    }
    if ((left > 0 && right > 0 && left > maximum / right) ||
        (left > 0 && right < 0 && right < minimum / left) ||
        (left < 0 && right > 0 && left < minimum / right) ||
        (left < 0 && right < 0 && left < maximum / right)) {
        throw std::runtime_error("integer overflow");
    }
    return left * right;
}

}

Interpreter::Interpreter(VmState& state, std::istream& input, std::ostream& output, Tracer* tracer)
    : state_(state), input_(input), output_(output), tracer_(tracer) {}

std::size_t Interpreter::registerIndex(const Operand& operand) const {
    if (operand.type != Operand::Type::Register) {
        throw std::runtime_error("expected register operand");
    }
    if (operand.value < 0 || static_cast<std::size_t>(operand.value) >= kRegisterCount) {
        throw std::runtime_error("register index out of range");
    }
    return static_cast<std::size_t>(operand.value);
}

std::int64_t Interpreter::value(const Operand& operand, const Program& program) const {
    switch (operand.type) {
        case Operand::Type::Register:
            return state_.r(registerIndex(operand));
        case Operand::Type::Immediate:
            return operand.value;
        case Operand::Type::Symbol:
        case Operand::Type::Label: {
            if (program.symbols.count(operand.text)) return program.symbols.at(operand.text);
            if (program.labels.count(operand.text)) {
                return static_cast<std::int64_t>(program.labels.at(operand.text));
            }
            if (operand.type == Operand::Type::Label) {
                throw std::runtime_error("unknown label: " + operand.text);
            }
            throw std::runtime_error("unknown symbol: " + operand.text);
        }
        case Operand::Type::Memory:
            return state_.memory[memoryAddress(operand, program)];
    }
    return 0;
}

std::size_t Interpreter::memoryAddress(const Operand& operand, const Program& program) const {
    std::int64_t address;
    if (operand.type == Operand::Type::Memory) {
        address = operand.value;
        if (!operand.text.empty()) {
            if (operand.text[0] == 'r' || operand.text[0] == 'R') {
                Operand registerOperand;
                registerOperand.type = Operand::Type::Register;
                try {
                    std::size_t parsed = 0;
                    registerOperand.value = std::stoll(operand.text.substr(1), &parsed);
                    if (parsed != operand.text.size() - 1) {
                        throw std::runtime_error("invalid register address");
                    }
                } catch (const std::exception&) {
                    throw std::runtime_error("invalid register address: " + operand.text);
                }
                address = state_.r(registerIndex(registerOperand));
            } else if (program.symbols.count(operand.text)) {
                address = program.symbols.at(operand.text);
            } else {
                throw std::runtime_error("unknown memory symbol: " + operand.text);
            }
        }
    } else {
        address = value(operand, program);
    }
    if (address < 0 || static_cast<std::size_t>(address) >= kMemorySize) {
        throw std::runtime_error("memory address out of range: " + std::to_string(address));
    }
    return static_cast<std::size_t>(address);
}

void Interpreter::expect(const Instruction& instruction, std::size_t count) const {
    if (instruction.operands.size() != count) {
        throw std::runtime_error("instruction " + opcodeName(instruction.opcode) +
                                 " expects " + std::to_string(count) +
                                 " operand(s) at line " + std::to_string(instruction.line));
    }
}

void Interpreter::run(Program& program) {
    steps_ = 0;
    returnAddresses_.clear();
    state_.halted = false;
    state_.pc = 0;
    if (!program.entryLabel.empty()) {
        auto it = program.labels.find(program.entryLabel);
        if (it == program.labels.end()) throw std::runtime_error("unknown entry label: " + program.entryLabel);
        state_.pc = static_cast<std::int64_t>(it->second);
    }

    const std::int64_t limit = 10'000'000;
    while (!state_.halted) {
        if (state_.pc < 0 || state_.pc >= static_cast<std::int64_t>(program.instructions.size())) {
            throw std::runtime_error("PC out of program range: " + std::to_string(state_.pc));
        }
        if (++steps_ > static_cast<std::size_t>(limit)) throw std::runtime_error("instruction limit exceeded");

        Instruction& instruction = program.instructions[static_cast<std::size_t>(state_.pc)];
        const std::int64_t instructionPc = state_.pc;
        if (tracer_) tracer_->trace(instructionPc, instruction, state_);
        ++state_.pc;
        try {
            switch (instruction.opcode) {
                case Opcode::Nop:
                    break;
                case Opcode::Halt:
                    state_.halted = true;
                    break;
                case Opcode::Mov: {
                    expect(instruction, 2);
                    state_.r(registerIndex(instruction.operands[0])) =
                        value(instruction.operands[1], program);
                    break;
                }
                case Opcode::Add:
                case Opcode::Sub:
                case Opcode::Mul:
                case Opcode::Div:
                case Opcode::Mod:
                case Opcode::And:
                case Opcode::Or:
                case Opcode::Xor: {
                    if (instruction.operands.size() == 2) {
                        expect(instruction, 2);
                    } else {
                        expect(instruction, 3);
                        state_.r(registerIndex(instruction.operands[0])) =
                            value(instruction.operands[1], program);
                    }
                    std::size_t dst = registerIndex(instruction.operands[0]);
                    std::int64_t a = state_.r(dst);
                    std::int64_t b = instruction.operands.size() == 2
                        ? value(instruction.operands[1], program)
                        : value(instruction.operands[2], program);
                    switch (instruction.opcode) {
                        case Opcode::Add: state_.r(dst) = checkedAdd(a, b); break;
                        case Opcode::Sub: state_.r(dst) = checkedSub(a, b); break;
                        case Opcode::Mul: state_.r(dst) = checkedMul(a, b); break;
                        case Opcode::Div:
                            if (b == 0) throw std::runtime_error("division by zero");
                            if (a == std::numeric_limits<std::int64_t>::min() && b == -1) {
                                throw std::runtime_error("integer overflow");
                            }
                            state_.r(dst) = a / b;
                            break;
                        case Opcode::Mod:
                            if (b == 0) throw std::runtime_error("division by zero");
                            if (a == std::numeric_limits<std::int64_t>::min() && b == -1) {
                                throw std::runtime_error("integer overflow");
                            }
                            state_.r(dst) = a % b;
                            break;
                        case Opcode::And: state_.r(dst) = a & b; break;
                        case Opcode::Or: state_.r(dst) = a | b; break;
                        case Opcode::Xor: state_.r(dst) = a ^ b; break;
                        default: break;
                    }
                    break;
                }
                case Opcode::Not: {
                    expect(instruction, 1);
                    std::size_t dst = registerIndex(instruction.operands[0]);
                    state_.r(dst) = ~state_.r(dst);
                    break;
                }
                case Opcode::Cmp: {
                    expect(instruction, 2);
                    std::int64_t a = value(instruction.operands[0], program);
                    std::int64_t b = value(instruction.operands[1], program);
                    state_.zero = a == b;
                    state_.negative = a < b;
                    break;
                }
                case Opcode::Jump:
                case Opcode::JumpIfZero:
                case Opcode::JumpIfNotZero:
                case Opcode::JumpIfLess:
                case Opcode::JumpIfLessOrEqual:
                case Opcode::JumpIfGreater:
                case Opcode::JumpIfGreaterOrEqual: {
                    expect(instruction, 1);
                    bool take = instruction.opcode == Opcode::Jump;
                    if (instruction.opcode == Opcode::JumpIfZero) take = state_.zero;
                    if (instruction.opcode == Opcode::JumpIfNotZero) take = !state_.zero;
                    if (instruction.opcode == Opcode::JumpIfLess) take = state_.negative;
                    if (instruction.opcode == Opcode::JumpIfLessOrEqual) take = state_.negative || state_.zero;
                    if (instruction.opcode == Opcode::JumpIfGreater) take = !state_.negative && !state_.zero;
                    if (instruction.opcode == Opcode::JumpIfGreaterOrEqual) take = !state_.negative;
                    if (take) {
                        if (instruction.operands[0].type != Operand::Type::Label) {
                            throw std::runtime_error("jump target must be a label");
                        }
                        auto it = program.labels.find(instruction.operands[0].text);
                        if (it == program.labels.end()) throw std::runtime_error("unknown label: " +
                            instruction.operands[0].text);
                        state_.pc = static_cast<std::int64_t>(it->second);
                    }
                    break;
                }
                case Opcode::Load: {
                    expect(instruction, 2);
                    std::size_t dst = registerIndex(instruction.operands[0]);
                    state_.r(dst) = state_.memory[memoryAddress(instruction.operands[1], program)];
                    break;
                }
                case Opcode::Store: {
                    expect(instruction, 2);
                    state_.memory[memoryAddress(instruction.operands[1], program)] =
                        value(instruction.operands[0], program);
                    break;
                }
                case Opcode::Input: {
                    expect(instruction, 1);
                    std::int64_t v;
                    if (!(input_ >> v)) throw std::runtime_error("failed to read integer input");
                    state_.r(registerIndex(instruction.operands[0])) = v;
                    break;
                }
                case Opcode::Print: {
                    expect(instruction, 1);
                    output_ << value(instruction.operands[0], program) << '\n';
                    break;
                }
                case Opcode::Push: {
                    expect(instruction, 1);
                    stack_.push(value(instruction.operands[0], program));
                    break;
                }
                case Opcode::Call: {
                    expect(instruction, 1);
                    const Operand& target = instruction.operands[0];
                    if (target.type != Operand::Type::Label) {
                        throw std::runtime_error("call target must be a label");
                    }
                    auto it = program.labels.find(target.text);
                    if (it == program.labels.end()) {
                        throw std::runtime_error("unknown label: " + target.text);
                    }
                    returnAddresses_.push_back(state_.pc);
                    state_.pc = static_cast<std::int64_t>(it->second);
                    break;
                }
                case Opcode::Ret:
                    expect(instruction, 0);
                    if (returnAddresses_.empty()) {
                        throw std::runtime_error("RET without matching CALL");
                    }
                    state_.pc = returnAddresses_.back();
                    returnAddresses_.pop_back();
                    break;
                case Opcode::Pop: {
                    expect(instruction, 1);
                    state_.r(registerIndex(instruction.operands[0])) = stack_.pop();
                    break;
                }
            }
        } catch (const std::exception& error) {
            throw std::runtime_error(error.what() + std::string(" (line ") +
                                     std::to_string(instruction.line) + ")");
        }
    }
}

}
