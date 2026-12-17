#include "core/interpreter.hpp"
#include "core/error.hpp"

#include <algorithm>
#include <cctype>
#include <limits>
#include <utility>

namespace vm {

namespace {

bool isRegisterName(const std::string& text) {
    if (text.size() < 2 || (text[0] != 'r' && text[0] != 'R')) {
        return false;
    }
    return std::all_of(text.begin() + 1, text.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
}

std::string findEnclosingLabel(const Program& program, std::size_t pc) {
    std::string best;
    std::size_t bestAddr = 0;
    bool found = false;
    for (const auto& [name, addr] : program.labels) {
        if (addr <= pc && (!found || addr > bestAddr || (addr == bestAddr && name < best))) {
            best = name;
            bestAddr = addr;
            found = true;
        }
    }
    return best;
}

std::int64_t checkedAdd(std::int64_t left, std::int64_t right) {
    if ((right > 0 && left > std::numeric_limits<std::int64_t>::max() - right) ||
        (right < 0 && left < std::numeric_limits<std::int64_t>::min() - right)) {
        throw VmError(ErrorCode::IntegerOverflow, "integer overflow");
    }
    return left + right;
}

std::int64_t checkedSub(std::int64_t left, std::int64_t right) {
    if ((right < 0 && left > std::numeric_limits<std::int64_t>::max() + right) ||
        (right > 0 && left < std::numeric_limits<std::int64_t>::min() + right)) {
        throw VmError(ErrorCode::IntegerOverflow, "integer overflow");
    }
    return left - right;
}

std::int64_t checkedMul(std::int64_t left, std::int64_t right) {
    const auto minimum = std::numeric_limits<std::int64_t>::min();
    const auto maximum = std::numeric_limits<std::int64_t>::max();
    if (left == 0 || right == 0) return 0;
    if ((left == -1 && right == minimum) || (right == -1 && left == minimum)) {
        throw VmError(ErrorCode::IntegerOverflow, "integer overflow");
    }
    if ((left > 0 && right > 0 && left > maximum / right) ||
        (left > 0 && right < 0 && right < minimum / left) ||
        (left < 0 && right > 0 && left < minimum / right) ||
        (left < 0 && right < 0 && left < maximum / right)) {
        throw VmError(ErrorCode::IntegerOverflow, "integer overflow");
    }
    return left * right;
}

} // namespace

Interpreter::Interpreter(VmState& state, std::istream& input, std::ostream& output,
                         ITraceSink* tracer, IDebugHook* debugger, IProfileHook* profiler)
    : state_(state), input_(input), output_(output), tracer_(tracer),
      debugger_(debugger), profiler_(profiler) {}

std::size_t Interpreter::registerIndex(const Operand& operand) const {
    if (operand.type != Operand::Type::Register) {
        throw VmError(ErrorCode::InvalidOperandType, "expected register operand");
    }
    if (operand.value < 0 || static_cast<std::size_t>(operand.value) >= kRegisterCount) {
        throw VmError(ErrorCode::RegisterOutOfRange, "register index out of range");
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
            throw VmError(ErrorCode::UnknownLabelOrSymbol,
                          (operand.type == Operand::Type::Label ? "unknown label: " : "unknown symbol: ") +
                          operand.text);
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
            if (isRegisterName(operand.text)) {
                Operand registerOperand;
                registerOperand.type = Operand::Type::Register;
                try {
                    std::size_t parsed = 0;
                    registerOperand.value = std::stoll(operand.text.substr(1), &parsed);
                    if (parsed != operand.text.size() - 1) {
                        throw VmError(ErrorCode::InvalidOperand, "invalid register address");
                    }
                } catch (const VmError&) {
                    throw;
                } catch (const std::exception&) {
                    throw VmError(ErrorCode::RegisterOutOfRange,
                                  "invalid register address: " + operand.text);
                }
                address = state_.r(registerIndex(registerOperand));
            } else if (program.symbols.count(operand.text)) {
                address = program.symbols.at(operand.text);
            } else {
                throw VmError(ErrorCode::UnknownLabelOrSymbol,
                              "unknown memory symbol: " + operand.text);
            }
        }
    } else {
        address = value(operand, program);
    }
    if (address < 0 || static_cast<std::size_t>(address) >= kMemorySize) {
        throw VmError(ErrorCode::MemoryOutOfRange,
                      "memory address out of range: " + std::to_string(address));
    }
    return static_cast<std::size_t>(address);
}

void Interpreter::expect(const Instruction& instruction, std::size_t count) const {
    if (instruction.operands.size() != count) {
        throw VmError(ErrorCode::InvalidOperandCount,
                      "instruction " + opcodeName(instruction.opcode) + " expects " +
                      std::to_string(count) + " operand(s)",
                      instruction.line, instruction.column);
    }
}

std::vector<std::string> Interpreter::buildCallStackNames(const Program& program, std::int64_t currentPc) const {
    std::vector<std::string> stackNames;
    if (callStack_.empty()) {
        std::string current = findEnclosingLabel(program, static_cast<std::size_t>(currentPc));
        if (!current.empty()) {
            stackNames.push_back(current);
        }
        return stackNames;
    }
    std::string root = program.entryLabel.empty() ? "<entry>" : program.entryLabel;
    stackNames.push_back(root);
    for (const auto& frame : callStack_) {
        stackNames.push_back(frame.functionName);
    }
    return stackNames;
}

void Interpreter::run(Program& program) {
    steps_ = 0;
    callStack_.clear();
    stack_.clear();
    frames_.clear();
    heap_.reset();
    handles_.clear();
    objects_.clear();
    for (const auto& cls : program.classes) {
        objects_.registerClass(cls);
    }
    state_.halted = false;
    state_.pc = 0;
    state_.symbols = program.symbols;

    if (program.instructions.empty()) {
        throw VmError(ErrorInfo{ErrorCode::EmptyProgram, "program contains no instructions",
                                program.sourceFile, 0, 0, std::nullopt, {}, {}});
    }

    if (!program.entryLabel.empty()) {
        auto it = program.labels.find(program.entryLabel);
        if (it == program.labels.end()) {
            throw VmError(ErrorInfo{ErrorCode::UnknownLabelOrSymbol,
                                    "unknown entry label: " + program.entryLabel,
                                    program.sourceFile, 0, 0, std::nullopt, {}, {}});
        }
        state_.pc = static_cast<std::int64_t>(it->second);
    }

#ifndef WVM_NO_PROFILER
    if (profiler_) {
        profiler_->onStart(program.entryLabel.empty() ? "<entry>" : program.entryLabel);
    }
#endif

    const std::size_t limit = 10'000'000;
    bool gcAfterTriggered = false;
    while (!state_.halted) {
        if (state_.pc < 0 || state_.pc >= static_cast<std::int64_t>(program.instructions.size())) {
            throw VmError(ErrorInfo{
                ErrorCode::PcOutOfRange,
                "PC out of program range: " + std::to_string(state_.pc),
                program.sourceFile,
                0,
                0,
                state_.pc,
                callStack_.empty() ? std::string{} : callStack_.back().functionName,
                callStack_.empty() ? std::vector<std::string>{} : buildCallStackNames(program, 0)
            });
        }
        const std::int64_t instructionPc = state_.pc;
        Instruction& instruction = program.instructions[static_cast<std::size_t>(instructionPc)];
        const std::string currentFunc = callStack_.empty()
            ? findEnclosingLabel(program, static_cast<std::size_t>(instructionPc))
            : callStack_.back().functionName;

        if (++steps_ > limit) {
            throw VmError(ErrorInfo{
                ErrorCode::InstructionLimitExceeded,
                "instruction limit exceeded",
                program.sourceFile,
                instruction.line,
                instruction.column,
                instructionPc,
                currentFunc,
                buildCallStackNames(program, instructionPc)
            });
        }

        if (debugger_) {
            if (!debugger_->beforeInstruction(instructionPc, instruction, program,
                                              state_, frames_, heap_.stats(), callStack_)) {
                state_.halted = true;
                break;
            }
        }
#ifndef WVM_NO_PROFILER
        if (profiler_) profiler_->onStep(static_cast<std::size_t>(instructionPc));
#endif
        if (tracer_) tracer_->trace(instructionPc, instruction, state_);
        const bool gcAfterDue = gcAfterSteps_.has_value() &&
                                !gcAfterTriggered && steps_ > *gcAfterSteps_;
        const bool gcAfterSafepoint = gcAfterDue &&
                                      program.stackMaps.contains(static_cast<std::size_t>(instructionPc));
        const bool gcAtRequestedPc = gcAtPc_.has_value() && *gcAtPc_ == instructionPc;
        if ((gcAtRequestedPc || gcAfterSafepoint) && instruction.opcode != Opcode::Gc) {
            gc_.collect(heap_, objects_, state_, program.stackMaps,
                        static_cast<std::size_t>(instructionPc), handles_, frames_, stack_, profiler_);
            if (gcAfterSafepoint) gcAfterTriggered = true;
        }
        ++state_.pc;
        try {
            switch (instruction.opcode) {
                case Opcode::Nop:
                    break;
                case Opcode::Halt:
                    state_.halted = true;
                    if (tracer_) tracer_->onHalt();
                    if (debugger_) debugger_->onHalt();
#ifndef WVM_NO_PROFILER
                    if (profiler_) profiler_->onHalt();
#endif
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
                            if (b == 0) throw VmError(ErrorCode::DivisionByZero, "division by zero");
                            if (a == std::numeric_limits<std::int64_t>::min() && b == -1) {
                                throw VmError(ErrorCode::IntegerOverflow, "integer overflow");
                            }
                            state_.r(dst) = a / b;
                            break;
                        case Opcode::Mod:
                            if (b == 0) throw VmError(ErrorCode::DivisionByZero, "division by zero");
                            if (a == std::numeric_limits<std::int64_t>::min() && b == -1) {
                                throw VmError(ErrorCode::IntegerOverflow, "integer overflow");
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
                            throw VmError(ErrorCode::InvalidOperandType, "jump target must be a label");
                        }
                        auto it = program.labels.find(instruction.operands[0].text);
                        if (it == program.labels.end()) {
                            throw VmError(ErrorCode::UnknownLabelOrSymbol,
                                          "unknown label: " + instruction.operands[0].text);
                        }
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
                    if (!(input_ >> v)) throw VmError(ErrorCode::InputError, "failed to read integer input");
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
                        throw VmError(ErrorCode::InvalidOperandType, "call target must be a label");
                    }
                    auto it = program.labels.find(target.text);
                    if (it == program.labels.end()) {
                        throw VmError(ErrorCode::UnknownLabelOrSymbol, "unknown label: " + target.text);
                    }
                    if (callStack_.size() >= kMaxCallDepth) {
                        throw VmError(ErrorCode::StackOverflow, "call stack overflow");
                    }
                    callStack_.push_back(CallFrame{state_.pc, target.text});
#ifndef WVM_NO_PROFILER
                    if (profiler_) profiler_->onCall(it->second, target.text);
#endif
                    state_.pc = static_cast<std::int64_t>(it->second);
                    break;
                }
                case Opcode::CallIndirect: {
                    expect(instruction, 1);
                    const std::size_t regIdx = registerIndex(instruction.operands[0]);
                    const std::int64_t targetPc = state_.r(regIdx);
                    if (targetPc < 0 ||
                        static_cast<std::size_t>(targetPc) >= program.instructions.size()) {
                        throw VmError(ErrorCode::PcOutOfRange,
                                      "CALLI target PC out of range: " + std::to_string(targetPc));
                    }
                    if (callStack_.size() >= kMaxCallDepth) {
                        throw VmError(ErrorCode::StackOverflow, "call stack overflow");
                    }
                    std::string targetLabel = findEnclosingLabel(program, static_cast<std::size_t>(targetPc));
                    if (targetLabel.empty()) {
                        targetLabel = "pc:" + std::to_string(targetPc);
                    }
                    callStack_.push_back(CallFrame{state_.pc, targetLabel});
#ifndef WVM_NO_PROFILER
                    if (profiler_) profiler_->onCall(static_cast<std::size_t>(targetPc), targetLabel);
#endif
                    state_.pc = targetPc;
                    break;
                }
                case Opcode::Ret:
                    expect(instruction, 0);
                    if (callStack_.empty()) {
                        throw VmError(ErrorCode::ReturnWithoutCall, "RET without matching CALL");
                    }
                    state_.pc = callStack_.back().returnPc;
                    callStack_.pop_back();
#ifndef WVM_NO_PROFILER
                    if (profiler_) profiler_->onReturn();
#endif
                    break;
                case Opcode::Enter: {
                    expect(instruction, 1);
                    const std::int64_t localCount = value(instruction.operands[0], program);
                    if (localCount < 0 || static_cast<std::size_t>(localCount) > FrameStack::kMaxLocals) {
                        throw VmError(ErrorCode::InvalidFrameSize,
                                      "invalid frame local count: " + std::to_string(localCount));
                    }
                    frames_.enter(instructionPc, currentFunc, static_cast<std::size_t>(localCount));
                    break;
                }
                case Opcode::Leave:
                    expect(instruction, 0);
                    frames_.leave();
                    break;
                case Opcode::Pop: {
                    expect(instruction, 1);
                    state_.r(registerIndex(instruction.operands[0])) = stack_.pop();
                    break;
                }
                case Opcode::New: {
                    expect(instruction, 2);
                    const std::size_t dst = registerIndex(instruction.operands[0]);
                    const std::int64_t cid = value(instruction.operands[1], program);
                    ObjectHeader* obj = objects_.allocateInstance(heap_, static_cast<std::uint32_t>(cid));
                    state_.r(dst) = reinterpret_cast<std::int64_t>(obj);
                    break;
                }
                case Opcode::NewArr: {
                    expect(instruction, 2);
                    const std::size_t dst = registerIndex(instruction.operands[0]);
                    const std::int64_t len = value(instruction.operands[1], program);
                    if (len < 0) {
                        throw VmError(ErrorCode::IndexOutOfBounds, "negative array length");
                    }
                    ObjectHeader* arr = objects_.allocateArray(heap_, static_cast<std::size_t>(len));
                    state_.r(dst) = reinterpret_cast<std::int64_t>(arr);
                    break;
                }
                case Opcode::GetF: {
                    expect(instruction, 3);
                    const std::size_t dst = registerIndex(instruction.operands[0]);
                    const std::int64_t ref = value(instruction.operands[1], program);
                    const std::int64_t fid = value(instruction.operands[2], program);
                    ObjectHeader* hdr = objects_.asObject(ref);
                    if (fid < 0 || static_cast<std::size_t>(fid) >= hdr->length) {
                        throw VmError(ErrorCode::IndexOutOfBounds, "field index out of range");
                    }
                    state_.r(dst) = hdr->slots()[static_cast<std::size_t>(fid)];
                    break;
                }
                case Opcode::PutF: {
                    expect(instruction, 3);
                    const std::int64_t ref = value(instruction.operands[0], program);
                    const std::int64_t fid = value(instruction.operands[1], program);
                    const std::int64_t val = value(instruction.operands[2], program);
                    ObjectHeader* hdr = objects_.asObject(ref);
                    if (fid < 0 || static_cast<std::size_t>(fid) >= hdr->length) {
                        throw VmError(ErrorCode::IndexOutOfBounds, "field index out of range");
                    }
                    hdr->slots()[static_cast<std::size_t>(fid)] = val;
                    GarbageCollector::writeBarrier(hdr, val);
                    break;
                }
                case Opcode::AGet: {
                    expect(instruction, 3);
                    const std::size_t dst = registerIndex(instruction.operands[0]);
                    const std::int64_t ref = value(instruction.operands[1], program);
                    const std::int64_t idx = value(instruction.operands[2], program);
                    ObjectHeader* hdr = objects_.asObject(ref);
                    if (idx < 0 || static_cast<std::size_t>(idx) >= hdr->length) {
                        throw VmError(ErrorCode::IndexOutOfBounds, "array index out of bounds");
                    }
                    state_.r(dst) = hdr->slots()[static_cast<std::size_t>(idx)];
                    break;
                }
                case Opcode::ASet: {
                    expect(instruction, 3);
                    const std::int64_t ref = value(instruction.operands[0], program);
                    const std::int64_t idx = value(instruction.operands[1], program);
                    const std::int64_t val = value(instruction.operands[2], program);
                    ObjectHeader* hdr = objects_.asObject(ref);
                    if (idx < 0 || static_cast<std::size_t>(idx) >= hdr->length) {
                        throw VmError(ErrorCode::IndexOutOfBounds, "array index out of bounds");
                    }
                    hdr->slots()[static_cast<std::size_t>(idx)] = val;
                    GarbageCollector::writeBarrier(hdr, val);
                    break;
                }
                case Opcode::Len: {
                    expect(instruction, 2);
                    const std::size_t dst = registerIndex(instruction.operands[0]);
                    const std::int64_t ref = value(instruction.operands[1], program);
                    ObjectHeader* hdr = objects_.asObject(ref);
                    state_.r(dst) = static_cast<std::int64_t>(hdr->length);
                    break;
                }
                case Opcode::InstanceOf: {
                    expect(instruction, 3);
                    const std::size_t dst = registerIndex(instruction.operands[0]);
                    const std::int64_t ref = value(instruction.operands[1], program);
                    const std::int64_t targetCid = value(instruction.operands[2], program);
                    if (ref == 0) {
                        state_.r(dst) = 0;
                    } else {
                        ObjectHeader* hdr = objects_.asObject(ref);
                        state_.r(dst) = objects_.isSubclassOf(
                            hdr->classId, static_cast<std::uint32_t>(targetCid)) ? 1 : 0;
                    }
                    break;
                }
                case Opcode::CheckCast: {
                    expect(instruction, 2);
                    const std::int64_t ref = value(instruction.operands[0], program);
                    const std::int64_t targetCid = value(instruction.operands[1], program);
                    if (ref != 0) {
                        ObjectHeader* hdr = objects_.asObject(ref);
                        if (!objects_.isSubclassOf(hdr->classId, static_cast<std::uint32_t>(targetCid))) {
                            throw VmError(ErrorCode::ClassCast,
                                          "cannot cast class " + std::to_string(hdr->classId) +
                                          " to " + std::to_string(targetCid));
                        }
                    }
                    break;
                }
                case Opcode::Gc: {
                    expect(instruction, 0);
                    if (gcAfterSafepoint) gcAfterTriggered = true;
                    gc_.collect(heap_, objects_, state_, program.stackMaps,
                                static_cast<std::size_t>(instructionPc), handles_, frames_, stack_, profiler_);
                    break;
                }
            }
        } catch (const VmError& error) {
            ErrorInfo info = error.info();
            if (info.file.empty()) info.file = program.sourceFile;
            if (info.line == 0) info.line = instruction.line;
            if (info.column == 0) info.column = instruction.column;
            if (!info.pc.has_value()) info.pc = instructionPc;
            if (info.function.empty()) info.function = currentFunc;
            if (info.callStack.empty()) info.callStack = buildCallStackNames(program, instructionPc);
            VmError enriched(std::move(info));
            if (tracer_) tracer_->onError(enriched.what());
            if (debugger_) debugger_->onError(enriched);
            throw enriched;
        } catch (const std::exception& error) {
            VmError enriched(ErrorInfo{
                ErrorCode::Unknown,
                error.what(),
                program.sourceFile,
                instruction.line,
                instruction.column,
                instructionPc,
                currentFunc,
                buildCallStackNames(program, instructionPc)
            });
            if (tracer_) tracer_->onError(enriched.what());
            if (debugger_) debugger_->onError(enriched);
            throw enriched;
        }
    }
}

} // namespace vm
