#include "core/assembler.hpp"
#include "core/error.hpp"
#include "core/interpreter.hpp"
#include "runtime/vm_state.hpp"
#include "tools/tracer.hpp"

#include <cassert>
#include <sstream>

int main() {
    // 1. Ring buffer capacity wrap-around & dump on HALT
    {
        vm::Program prog = vm::Assembler::assembleText(R"(
            MOV r0, 1
            MOV r1, 2
            ADD r0, r1
            PRINT r0
            HALT
        )");
        vm::VmState state;
        std::ostringstream out;
        std::ostringstream traceOut;
        vm::Tracer tracer(traceOut, 3);
        vm::Interpreter vm(state, std::cin, out, &tracer);
        vm.run(prog);

        assert(out.str() == "3\n");
        const auto entries = tracer.entries();
        assert(entries.size() == 3);
        assert(entries[0].pc == 2);
        assert(entries[1].pc == 3);
        assert(entries[2].pc == 4);
        assert(traceOut.str().find("ADD r0, r1") != std::string::npos);
        assert(traceOut.str().find("HALT") != std::string::npos);
    }

    // 2. Dump on error
    {
        vm::Program prog = vm::Assembler::assembleText(R"(
            MOV r0, 10
            DIV r0, 0
            HALT
        )");
        vm::VmState state;
        std::ostringstream out;
        std::ostringstream traceOut;
        vm::Tracer tracer(traceOut, 16);
        vm::Interpreter vm(state, std::cin, out, &tracer);
        bool caught = false;
        try {
            vm.run(prog);
        } catch (const vm::VmError&) {
            caught = true;
        }
        assert(caught);
        assert(traceOut.str().find("DIV r0, 0") != std::string::npos);
        assert(traceOut.str().find("TRACE ERROR:") != std::string::npos);
    }

    // 3. Disabled tracer (nullptr) runs cleanly with zero trace overhead
    {
        vm::Program prog = vm::Assembler::assembleText(R"(
            MOV r0, 1000
        loop:
            SUB r0, 1
            CMP r0, 0
            JG loop
            HALT
        )");
        vm::VmState state;
        std::ostringstream out;
        vm::Interpreter vm(state, std::cin, out, nullptr);
        vm.run(prog);
        assert(state.halted);
        assert(state.r(0) == 0);
    }

    return 0;
}
