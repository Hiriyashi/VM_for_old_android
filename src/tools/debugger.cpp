#include "tools/debugger.hpp"
#include "core/disassembler.hpp"
#include "core/interpreter.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace vm {

namespace {

std::string trimCopy(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    return s;
}

bool isDigits(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
}

} // namespace

Debugger::Debugger(std::istream& cmdIn, std::ostream& cmdOut, bool interactive, Tracer* tracer)
    : cmdIn_(cmdIn), cmdOut_(cmdOut), interactive_(interactive), tracer_(tracer) {}

bool Debugger::hitsBreakpoint(std::int64_t pc, const Instruction& inst, const Program& prog) const {
    for (const auto& bp : breakpoints_) {
        if (bp.kind == Breakpoint::Kind::Pc && static_cast<std::int64_t>(bp.value) == pc) {
            return true;
        }
        if (bp.kind == Breakpoint::Kind::Line && bp.value == inst.line) {
            return true;
        }
        if (bp.kind == Breakpoint::Kind::Label) {
            auto it = prog.labels.find(bp.label);
            if (it != prog.labels.end() && static_cast<std::int64_t>(it->second) == pc) {
                return true;
            }
        }
    }
    return false;
}

bool Debugger::beforeInstruction(std::int64_t pc, const Instruction& inst, const Program& prog,
                                 const VmState& state, const FrameStack& frames,
                                 const HeapStats& heapStats,
                                 const std::vector<CallFrame>& callStack) {
    bool shouldStop = hitsBreakpoint(pc, inst, prog);
    if (!shouldStop) {
        switch (mode_) {
            case RunMode::StepInto:
                shouldStop = true;
                break;
            case RunMode::StepOver:
                shouldStop = callStack.size() <= targetDepth_;
                break;
            case RunMode::StepOut:
                shouldStop = callStack.size() < targetDepth_;
                break;
            case RunMode::Continue:
                shouldStop = false;
                break;
        }
    }
    if (!shouldStop) {
        return true;
    }

    cmdOut_ << "STOP pc=" << pc << " line=" << inst.line << " "
            << Disassembler::formatInstruction(inst) << '\n';
    return runCommandLoop(pc, inst, prog, state, frames, heapStats, callStack);
}

bool Debugger::runCommandLoop(std::int64_t pc, const Instruction& inst, const Program& prog,
                              const VmState& state, const FrameStack& frames,
                              const HeapStats& heapStats,
                              const std::vector<CallFrame>& callStack) {
    (void)pc;
    (void)inst;
    std::string rawLine;
    while (true) {
        if (interactive_) {
            cmdOut_ << "(dbg) " << std::flush;
        }
        if (!std::getline(cmdIn_, rawLine)) {
            return false;
        }
        if (auto pos = rawLine.find('#'); pos != std::string::npos) {
            rawLine.erase(pos);
        }
        std::string line = trimCopy(rawLine);
        if (line.empty()) {
            continue;
        }

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "quit" || cmd == "q") {
            cmdOut_ << "QUIT\n";
            return false;
        }
        if (cmd == "continue" || cmd == "c") {
            mode_ = RunMode::Continue;
            return true;
        }
        if (cmd == "step" || cmd == "s") {
            mode_ = RunMode::StepInto;
            return true;
        }
        if (cmd == "next" || cmd == "n") {
            mode_ = RunMode::StepOver;
            targetDepth_ = callStack.size();
            return true;
        }
        if (cmd == "finish" || cmd == "f") {
            mode_ = RunMode::StepOut;
            targetDepth_ = callStack.size();
            return true;
        }
        if (cmd == "break" || cmd == "b") {
            std::string arg;
            iss >> arg;
            if (arg.empty()) {
                cmdOut_ << "ERR: break requires <label|pc|line:N>\n";
                continue;
            }
            Breakpoint bp;
            bp.id = nextBpId_++;
            if (arg.rfind("line:", 0) == 0 && isDigits(arg.substr(5))) {
                bp.kind = Breakpoint::Kind::Line;
                bp.value = std::stoull(arg.substr(5));
            } else if (isDigits(arg)) {
                bp.kind = Breakpoint::Kind::Pc;
                bp.value = std::stoull(arg);
            } else if (prog.labels.count(arg)) {
                bp.kind = Breakpoint::Kind::Label;
                bp.label = arg;
            } else {
                cmdOut_ << "ERR: unknown breakpoint target '" << arg << "'\n";
                continue;
            }
            breakpoints_.push_back(bp);
            cmdOut_ << "BP " << bp.id << " set\n";
            continue;
        }
        if (cmd == "delete" || cmd == "d") {
            std::size_t id = 0;
            if (!(iss >> id)) {
                cmdOut_ << "ERR: delete requires <id>\n";
                continue;
            }
            auto it = std::remove_if(breakpoints_.begin(), breakpoints_.end(),
                                     [id](const Breakpoint& b) { return b.id == id; });
            if (it == breakpoints_.end()) {
                cmdOut_ << "ERR: breakpoint " << id << " not found\n";
            } else {
                breakpoints_.erase(it, breakpoints_.end());
                cmdOut_ << "BP " << id << " deleted\n";
            }
            continue;
        }
        if (cmd == "info") {
            std::string sub;
            iss >> sub;
            if (sub == "regs") {
                cmdOut_ << "REGS";
                for (std::size_t i = 0; i < kRegisterCount; ++i) {
                    cmdOut_ << " r" << i << "=" << state.r(i);
                }
                cmdOut_ << " Z=" << state.zero << " N=" << state.negative << '\n';
            } else if (sub == "stack") {
                cmdOut_ << "CALL_STACK depth=" << callStack.size();
                for (const auto& f : callStack) {
                    cmdOut_ << " " << f.functionName << "(ret=" << f.returnPc << ")";
                }
                cmdOut_ << '\n';
            } else if (sub == "frames") {
                cmdOut_ << "FRAMES depth=" << frames.depth();
                for (const auto& f : frames.frames()) {
                    cmdOut_ << " " << f.functionLabel << "(pc=" << f.pc
                            << ",locals=" << f.localCount << ")";
                }
                cmdOut_ << '\n';
            } else if (sub == "locals") {
                if (frames.empty()) {
                    cmdOut_ << "LOCALS none\n";
                } else {
                    const Frame& f = frames.current();
                    cmdOut_ << "LOCALS count=" << f.localCount;
                    for (std::size_t i = 0; i < f.localCount; ++i) {
                        cmdOut_ << " l" << i << "=" << frames.getLocal(i);
                    }
                    cmdOut_ << '\n';
                }
            } else if (sub == "heap") {
                cmdOut_ << "HEAP used=" << heapStats.usedBytes
                        << " free=" << heapStats.freeBytes
                        << " capacity=" << heapStats.capacityBytes
                        << " peak=" << heapStats.peakBytes
                        << " objects=" << heapStats.objectCount << '\n';
            } else if (sub == "trace") {
                if (tracer_) {
                    tracer_->dump(cmdOut_);
                } else {
                    cmdOut_ << "TRACE disabled\n";
                }
            } else {
                cmdOut_ << "ERR: unknown info target '" << sub << "'\n";
            }
            continue;
        }
        if (cmd == "print" || cmd == "p") {
            std::string expr;
            iss >> expr;
            if (expr.size() >= 2 && (expr[0] == 'r' || expr[0] == 'R') && isDigits(expr.substr(1))) {
                std::size_t idx = std::stoull(expr.substr(1));
                if (idx < kRegisterCount) {
                    cmdOut_ << expr << "=" << state.r(idx) << '\n';
                } else {
                    cmdOut_ << "ERR: register out of range\n";
                }
            } else if (expr.size() >= 3 && expr.front() == '[' && expr.back() == ']' &&
                       isDigits(expr.substr(1, expr.size() - 2))) {
                std::size_t addr = std::stoull(expr.substr(1, expr.size() - 2));
                if (addr < kMemorySize) {
                    cmdOut_ << expr << "=" << state.memory[addr] << '\n';
                } else {
                    cmdOut_ << "ERR: memory address out of range\n";
                }
            } else {
                cmdOut_ << "ERR: unsupported print expression '" << expr << "'\n";
            }
            continue;
        }
        if (cmd == "help" || cmd == "h") {
            cmdOut_ << "Commands: break, delete, continue, step, next, finish, info <regs|stack|frames|locals|heap|trace>, print <rN|[addr]>, quit\n";
            continue;
        }
        cmdOut_ << "ERR: unknown command '" << cmd << "'\n";
    }
}

void Debugger::onError(const VmError& err) {
    cmdOut_ << "DEBUG ERROR: " << err.what() << '\n';
    if (tracer_) {
        tracer_->dump(cmdOut_);
    }
}

void Debugger::onHalt() {
    cmdOut_ << "HALTED\n";
}

} // namespace vm
