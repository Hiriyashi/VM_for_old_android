#include "core/verifier.hpp"
#include "runtime/vm_state.hpp"

#include <algorithm>
#include <queue>
#include <cctype>

namespace vm {

namespace {

bool isBranchOpcode(Opcode op) {
    return op == Opcode::Jump || op == Opcode::JumpIfZero || op == Opcode::JumpIfNotZero ||
           op == Opcode::JumpIfLess || op == Opcode::JumpIfLessOrEqual ||
           op == Opcode::JumpIfGreater || op == Opcode::JumpIfGreaterOrEqual;
}

bool isRegister(const Operand& op) {
    return op.type == Operand::Type::Register && op.value >= 0 &&
           static_cast<std::size_t>(op.value) < kRegisterCount;
}

bool isRegisterName(const std::string& text) {
    return text.size() >= 2 && (text[0] == 'r' || text[0] == 'R') &&
        std::all_of(text.begin() + 1, text.end(), [](unsigned char c) {
            return std::isdigit(c) != 0;
        });
}

bool isValueOperand(const Operand& op) {
    return op.type == Operand::Type::Register || op.type == Operand::Type::Immediate ||
        op.type == Operand::Type::Label || op.type == Operand::Type::Symbol ||
        op.type == Operand::Type::Memory;
}

VerifierResult fail(ErrorCode code, std::string msg, const Program& prog,
                    std::size_t line = 0, std::size_t col = 0,
                    std::optional<std::int64_t> pc = std::nullopt) {
    VerifierResult res;
    res.ok = false;
    res.error = ErrorInfo{code, std::move(msg), prog.sourceFile, line, col, pc, {}, {}};
    return res;
}

} // namespace

VerifierResult Verifier::verify(const Program& program, ImportResolver importHook) {
    (void)importHook;
    VerifierResult result;

    // V1: non-empty program and valid .entry
    if (program.instructions.empty()) {
        return fail(ErrorCode::EmptyProgram, "program contains no instructions", program);
    }
    std::size_t entryPc = 0;
    if (!program.entryLabel.empty()) {
        auto it = program.labels.find(program.entryLabel);
        if (it == program.labels.end() || it->second >= program.instructions.size()) {
            return fail(ErrorCode::UnknownLabelOrSymbol,
                        "entry label '" + program.entryLabel + "' not found in .text", program);
        }
        entryPc = it->second;
    }

    // V2-V6: per-instruction static checks
    for (std::size_t pc = 0; pc < program.instructions.size(); ++pc) {
        const Instruction& inst = program.instructions[pc];
        const std::size_t count = inst.operands.size();
        bool validCount = false;
        switch (inst.opcode) {
            case Opcode::Nop:
            case Opcode::Halt:
            case Opcode::Ret:
            case Opcode::Leave:
            case Opcode::Gc:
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
            case Opcode::CallIndirect:
            case Opcode::Enter:
                validCount = count == 1;
                break;
            case Opcode::Mov:
            case Opcode::Cmp:
            case Opcode::Load:
            case Opcode::Store:
            case Opcode::New:
            case Opcode::NewArr:
            case Opcode::Len:
            case Opcode::CheckCast:
                validCount = count == 2;
                break;
            case Opcode::GetF:
            case Opcode::PutF:
            case Opcode::AGet:
            case Opcode::ASet:
            case Opcode::InstanceOf:
                validCount = count == 3;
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
            return fail(ErrorCode::InvalidOperandCount,
                        "invalid operand count for " + opcodeName(inst.opcode),
                        program, inst.line, inst.column, static_cast<std::int64_t>(pc));
        }

        // V4: register bounds
        for (const Operand& op : inst.operands) {
            if (op.type == Operand::Type::Register &&
                (op.value < 0 || static_cast<std::size_t>(op.value) >= kRegisterCount)) {
                return fail(ErrorCode::RegisterOutOfRange, "register index out of range",
                            program, inst.line, op.column, static_cast<std::int64_t>(pc));
            }
            // V5: statically known memory bounds [0, 4096)
            if (op.type == Operand::Type::Memory) {
                if (op.text.empty()) {
                    if (op.value < 0 || static_cast<std::size_t>(op.value) >= kMemorySize) {
                        return fail(ErrorCode::MemoryOutOfRange,
                                    "static memory address out of range: " + std::to_string(op.value),
                                    program, inst.line, op.column, static_cast<std::int64_t>(pc));
                    }
                } else if (program.symbols.count(op.text)) {
                    const std::int64_t addr = program.symbols.at(op.text);
                    if (addr < 0 || static_cast<std::size_t>(addr) >= kMemorySize) {
                        return fail(ErrorCode::MemoryOutOfRange,
                                    "static memory address out of range: " + std::to_string(addr),
                                    program, inst.line, op.column, static_cast<std::int64_t>(pc));
                    }
                }
            }
            // V6: .word constant defined before use
            if ((op.type == Operand::Type::Label || op.type == Operand::Type::Memory) &&
                !op.text.empty() && program.symbols.count(op.text)) {
                auto lineIt = program.symbolLines.find(op.text);
                if (lineIt != program.symbolLines.end() && lineIt->second > inst.line) {
                    return fail(ErrorCode::UndefinedWord,
                                "constant '" + op.text + "' used before .word definition",
                                program, inst.line, op.column, static_cast<std::int64_t>(pc));
                }
            }
            if (op.type == Operand::Type::Label && !program.labels.count(op.text) &&
                !program.symbols.count(op.text)) {
                return fail(ErrorCode::UnknownLabelOrSymbol,
                            "unknown label or constant '" + op.text + "'",
                            program, inst.line, op.column, static_cast<std::int64_t>(pc));
            }
            if (op.type == Operand::Type::Memory && !op.text.empty() &&
                !isRegisterName(op.text) && !program.symbols.count(op.text)) {
                return fail(ErrorCode::UnknownLabelOrSymbol,
                            "unknown memory constant '" + op.text + "'",
                            program, inst.line, op.column, static_cast<std::int64_t>(pc));
            }
            if (op.type == Operand::Type::Memory && isRegisterName(op.text)) {
                std::size_t index = 0;
                bool outOfRange = false;
                for (std::size_t i = 1; i < op.text.size(); ++i) {
                    const unsigned digit = static_cast<unsigned>(op.text[i] - '0');
                    if (index > (kRegisterCount - digit) / 10) {
                        outOfRange = true;
                        break;
                    }
                    index = index * 10 + digit;
                    if (index >= kRegisterCount) {
                        outOfRange = true;
                        break;
                    }
                }
                if (outOfRange) {
                    return fail(ErrorCode::RegisterOutOfRange,
                                "register memory index out of range: " + op.text,
                                program, inst.line, op.column, static_cast<std::int64_t>(pc));
                }
            }
        }

        // V3: operand kinds
        if ((inst.opcode == Opcode::Mov || inst.opcode == Opcode::Not ||
             inst.opcode == Opcode::Input || inst.opcode == Opcode::Pop ||
             inst.opcode == Opcode::CallIndirect || inst.opcode == Opcode::Add ||
             inst.opcode == Opcode::Sub || inst.opcode == Opcode::Mul ||
             inst.opcode == Opcode::Div || inst.opcode == Opcode::Mod ||
             inst.opcode == Opcode::And || inst.opcode == Opcode::Or ||
             inst.opcode == Opcode::Xor) &&
            !isRegister(inst.operands[0])) {
            return fail(ErrorCode::InvalidOperandType, "expected register operand",
                        program, inst.line, inst.operands[0].column, static_cast<std::int64_t>(pc));
        }
        if (inst.opcode == Opcode::Load &&
            (!isRegister(inst.operands[0]) || inst.operands[1].type != Operand::Type::Memory)) {
            return fail(ErrorCode::InvalidOperandType, "LOAD expects register and memory operand",
                        program, inst.line, inst.column, static_cast<std::int64_t>(pc));
        }
        if (inst.opcode == Opcode::Store && inst.operands[1].type != Operand::Type::Memory) {
            return fail(ErrorCode::InvalidOperandType, "STORE expects memory operand",
                        program, inst.line, inst.operands[1].column, static_cast<std::int64_t>(pc));
        }
        bool badObjectOperands = false;
        switch (inst.opcode) {
            case Opcode::New:
                badObjectOperands = !isRegister(inst.operands[0]) ||
                    !isValueOperand(inst.operands[1]);
                break;
            case Opcode::NewArr:
                badObjectOperands = !isRegister(inst.operands[0]) ||
                    !isValueOperand(inst.operands[1]);
                break;
            case Opcode::GetF:
            case Opcode::AGet:
                badObjectOperands = !isRegister(inst.operands[0]) ||
                    !isValueOperand(inst.operands[1]) || !isValueOperand(inst.operands[2]);
                break;
            case Opcode::PutF:
            case Opcode::ASet:
                badObjectOperands = !isValueOperand(inst.operands[0]) ||
                    !isValueOperand(inst.operands[1]) || !isValueOperand(inst.operands[2]);
                break;
            case Opcode::Len:
            case Opcode::InstanceOf:
                badObjectOperands = !isRegister(inst.operands[0]) ||
                    !isValueOperand(inst.operands[1]);
                if (inst.opcode == Opcode::InstanceOf) {
                    badObjectOperands = badObjectOperands || !isValueOperand(inst.operands[2]);
                }
                break;
            case Opcode::CheckCast:
                badObjectOperands = !isValueOperand(inst.operands[0]) ||
                    !isValueOperand(inst.operands[1]);
                break;
            default:
                break;
        }
        if (badObjectOperands) {
            return fail(ErrorCode::InvalidOperandType,
                        "invalid object instruction operands for " + opcodeName(inst.opcode),
                        program, inst.line, inst.column, static_cast<std::int64_t>(pc));
        }
        if (inst.opcode == Opcode::Enter &&
            inst.operands[0].type == Operand::Type::Immediate &&
            inst.operands[0].value < 0) {
            return fail(ErrorCode::InvalidFrameSize, "ENTER local count must be non-negative",
                        program, inst.line, inst.operands[0].column,
                        static_cast<std::int64_t>(pc));
        }

        // V2: branch / CALL target exists
        if (isBranchOpcode(inst.opcode) || inst.opcode == Opcode::Call) {
            const Operand& target = inst.operands[0];
            auto it = program.labels.find(target.text);
            if (target.type != Operand::Type::Label || it == program.labels.end() ||
                it->second >= program.instructions.size()) {
                return fail(ErrorCode::UnknownLabelOrSymbol,
                            "unknown branch/call target '" + target.text + "'",
                            program, inst.line, target.column, static_cast<std::int64_t>(pc));
            }
        }
    }

    // V7 & V8: CFG walk for CALL/RET and ENTER/LEAVE balance + V9 stack maps + V10 unreachable
    struct CfgState {
        std::size_t pc;
        int callDepth;
        int frameDepth;
    };
    std::vector<bool> visited(program.instructions.size(), false);
    std::vector<int> seenFrameDepth(program.instructions.size(), -1);
    std::queue<CfgState> worklist;
    worklist.push({entryPc, 0, 0});

    // Also seed CALL targets as function entries (callDepth=1, frameDepth=0)
    for (const Instruction& inst : program.instructions) {
        if (inst.opcode == Opcode::Call) {
            auto it = program.labels.find(inst.operands[0].text);
            if (it != program.labels.end()) {
                worklist.push({it->second, 1, 0});
            }
        }
    }

    constexpr std::uint64_t kConservativeRegisterMask =
        (1ULL << kRegisterCount) - 1;
    while (!worklist.empty()) {
        CfgState st = worklist.front();
        worklist.pop();
        if (st.pc >= program.instructions.size()) continue;
        if (visited[st.pc]) {
            if (seenFrameDepth[st.pc] != st.frameDepth) {
                const Instruction& inst = program.instructions[st.pc];
                return fail(ErrorCode::CfgFrameDepthError, "inconsistent frame depth at merge point",
                            program, inst.line, inst.column, static_cast<std::int64_t>(st.pc));
            }
            continue;
        }
        visited[st.pc] = true;
        seenFrameDepth[st.pc] = st.frameDepth;

        const Instruction& inst = program.instructions[st.pc];
        if (inst.opcode == Opcode::Ret) {
            if (st.callDepth <= 0) {
                return fail(ErrorCode::CfgCallDepthError, "RET without matching CALL on path",
                            program, inst.line, inst.column, static_cast<std::int64_t>(st.pc));
            }
            continue;
        }
        if (inst.opcode == Opcode::Halt) {
            if (st.frameDepth != 0) {
                return fail(ErrorCode::CfgFrameDepthError, "unclosed ENTER frame at HALT",
                            program, inst.line, inst.column, static_cast<std::int64_t>(st.pc));
            }
            continue;
        }

        int nextFrame = st.frameDepth;
        if (inst.opcode == Opcode::Enter) {
            ++nextFrame;
        } else if (inst.opcode == Opcode::Leave) {
            if (nextFrame <= 0) {
                return fail(ErrorCode::CfgFrameDepthError, "LEAVE without matching ENTER on path",
                            program, inst.line, inst.column, static_cast<std::int64_t>(st.pc));
            }
            --nextFrame;
        }

        if (inst.opcode == Opcode::Call || inst.opcode == Opcode::CallIndirect ||
            inst.opcode == Opcode::Gc || inst.opcode == Opcode::New ||
            inst.opcode == Opcode::NewArr) {
            result.stackMaps[st.pc] = StackMapEntry{
                st.pc, kConservativeRegisterMask, kConservativeRegisterMask, false};
        }

        if (isBranchOpcode(inst.opcode)) {
            const std::size_t targetPc = program.labels.at(inst.operands[0].text);
            if (targetPc <= st.pc) {
                result.stackMaps[st.pc] = StackMapEntry{
                    st.pc, kConservativeRegisterMask, kConservativeRegisterMask, true};
            }
            worklist.push({targetPc, st.callDepth, nextFrame});
            if (inst.opcode != Opcode::Jump && st.pc + 1 < program.instructions.size()) {
                worklist.push({st.pc + 1, st.callDepth, nextFrame});
            }
        } else if (st.pc + 1 < program.instructions.size()) {
            worklist.push({st.pc + 1, st.callDepth, nextFrame});
        }
    }

    // V10: unreachable code warning
    for (std::size_t pc = 0; pc < program.instructions.size(); ++pc) {
        if (!visited[pc]) {
            std::string wCode = "W1002";
            std::string wMsg = "unreachable instruction";
            if (pc > 0 && program.instructions[pc - 1].opcode == Opcode::Halt) {
                wCode = "W1001";
                wMsg = "unreachable instruction after HALT";
            } else if (pc > 0 && program.instructions[pc - 1].opcode == Opcode::Jump) {
                wCode = "W1002";
                wMsg = "unreachable instruction after JMP";
            }
            result.warnings.push_back(VerifierWarning{
                std::move(wCode),
                pc,
                program.instructions[pc].line,
                program.instructions[pc].column,
                std::move(wMsg)});
        }
    }

    result.ok = true;
    return result;
}

void Verifier::verifyOrThrow(Program& program, ImportResolver importHook) {
    VerifierResult res = verify(program, importHook);
    if (!res.ok) {
        throw VmError(*res.error);
    }
    program.stackMaps = std::move(res.stackMaps);
}

} // namespace vm
