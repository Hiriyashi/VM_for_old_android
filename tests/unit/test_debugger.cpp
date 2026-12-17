#include "core/assembler.hpp"
#include "core/error.hpp"
#include "core/interpreter.hpp"
#include "runtime/vm_state.hpp"
#include "tools/debugger.hpp"
#include "tools/tracer.hpp"

#include <cassert>
#include <fstream>
#include <sstream>

int main() {
    // 1. Scripted breakpoint + info regs + info frames on fib.vm
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/tests/programs/fib.vm");
        std::ifstream script(SOURCE_DIR "/tests/debug-scripts/fib_break.txt");
        assert(script.is_open());
        std::ostringstream dbgOut;
        std::ostringstream progOut;
        vm::VmState state;
        vm::Debugger dbg(script, dbgOut, false);
        vm::Interpreter vm(state, std::cin, progOut, nullptr, &dbg);
        vm.run(prog);
        assert(progOut.str() == "55\n");
        assert(dbgOut.str().find("BP 1 set") != std::string::npos);
        assert(dbgOut.str().find("REGS r0=10") != std::string::npos);
        assert(dbgOut.str().find("HEAP used=0 free=") != std::string::npos);
        assert(dbgOut.str().find("HALTED") != std::string::npos);
    }

    // 2. Step-into, step-over (next), print r0 on call_chain.vm
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/tests/programs/call_chain.vm");
        std::ifstream script(SOURCE_DIR "/tests/debug-scripts/step_through.txt");
        assert(script.is_open());
        std::ostringstream dbgOut;
        std::ostringstream progOut;
        vm::VmState state;
        vm::Debugger dbg(script, dbgOut, false);
        vm::Interpreter vm(state, std::cin, progOut, nullptr, &dbg);
        vm.run(prog);
        assert(progOut.str() == "15\n");
        assert(dbgOut.str().find("r0=15") != std::string::npos);
    }

    // 3. Error-stop with tracer dump
    {
        vm::Program prog = vm::Assembler::assembleText("MOV r0, 1\nDIV r0, 0\nHALT\n");
        std::ifstream script(SOURCE_DIR "/tests/debug-scripts/error_stop.txt");
        assert(script.is_open());
        std::ostringstream dbgOut;
        std::ostringstream traceOut;
        vm::VmState state;
        vm::Tracer tracer(traceOut, 16);
        vm::Debugger dbg(script, dbgOut, false, &tracer);
        vm::Interpreter vm(state, std::cin, std::cout, &tracer, &dbg);
        bool caught = false;
        try {
            vm.run(prog);
        } catch (const vm::VmError&) {
            caught = true;
        }
        assert(caught);
        assert(dbgOut.str().find("DEBUG ERROR:") != std::string::npos);
        assert(dbgOut.str().find("DIV r0, 0") != std::string::npos);
    }

    return 0;
}
