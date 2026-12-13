#include "core/assembler.hpp"
#include "core/error.hpp"
#include "core/interpreter.hpp"
#include "runtime/vm_state.hpp"

#include <cassert>
#include <sstream>

int main() {
    // 1. Recursive Fibonacci with ENTER/LEAVE + PUSH/POP
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/tests/programs/fib.vm");
        vm::VmState state;
        std::ostringstream out;
        vm::Interpreter vm(state, std::cin, out);
        vm.run(prog);
        assert(out.str() == "55\n");
        assert(vm.frames().empty());
        assert(vm.dataStack().empty());
    }

    // 2. Call chain A -> B -> C returning values in r0
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/tests/programs/call_chain.vm");
        vm::VmState state;
        std::ostringstream out;
        vm::Interpreter vm(state, std::cin, out);
        vm.run(prog);
        // ((5 + 3) * 2) - 1 = 15
        assert(out.str() == "15\n");
        assert(vm.frames().empty());
    }

    // 3. ENTER/LEAVE does not touch data stack
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/tests/programs/enter_leave.vm");
        vm::VmState state;
        std::ostringstream out;
        vm::Interpreter vm(state, std::cin, out);
        vm.run(prog);
        assert(out.str() == "15\n777\n");
        assert(vm.frames().empty());
        assert(vm.dataStack().empty());
    }

    // 4. CALLI indirect call through register
    {
        vm::Program prog = vm::Assembler::assembleText(R"(
            .entry start
        start:
            MOV r1, target
            MOV r0, 20
            CALLI r1
            PRINT r0
            HALT
        target:
            ENTER 1
            ADD r0, 22
            LEAVE
            RET
        )");
        vm::VmState state;
        std::ostringstream out;
        vm::Interpreter vm(state, std::cin, out);
        vm.run(prog);
        assert(out.str() == "42\n");
    }

    // 5. LEAVE without ENTER -> structured error with PC and line
    {
        vm::Program prog = vm::Assembler::assembleText("LEAVE\nHALT\n");
        vm::VmState state;
        vm::Interpreter vm(state);
        bool caught = false;
        try {
            vm.run(prog);
        } catch (const vm::VmError& err) {
            caught = (err.code() == vm::ErrorCode::LeaveWithoutEnter &&
                      err.info().pc == 0 && err.info().line == 1);
        }
        assert(caught);
    }

    // 6. RET without CALL -> structured error with PC and line
    {
        vm::Program prog = vm::Assembler::assembleText("NOP\nRET\n");
        vm::VmState state;
        vm::Interpreter vm(state);
        bool caught = false;
        try {
            vm.run(prog);
        } catch (const vm::VmError& err) {
            caught = (err.code() == vm::ErrorCode::ReturnWithoutCall &&
                      err.info().pc == 1 && err.info().line == 2);
        }
        assert(caught);
    }

    // 7. Deep recursion stack overflow with function label and call stack
    {
        vm::Program prog = vm::Assembler::assembleText(R"(
            .entry start
        start:
            CALL boom
            HALT
        boom:
            ENTER 1
            CALL boom
            LEAVE
            RET
        )");
        vm::VmState state;
        vm::Interpreter vm(state);
        bool caught = false;
        try {
            vm.run(prog);
        } catch (const vm::VmError& err) {
            caught = (err.code() == vm::ErrorCode::StackOverflow &&
                      err.info().function == "boom" &&
                      !err.info().callStack.empty());
        }
        assert(caught);
    }
    return 0;
}
