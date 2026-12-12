#include "core/interpreter.hpp"
#include "core/loader.hpp"
#include "runtime/vm_state.hpp"

#include <cassert>
#include <sstream>

int main() {
    vm::VmState state;
    vm::Program loop = vm::Loader::parseText(R"(
        .entry start
        start:
            MOV r0, 1
            MOV r1, 5
        loop:
            MUL r0, r0, 2
            SUB r1, 1
            CMP r1, 0
            JG loop
            PRINT r0
            HALT
    )");
    std::ostringstream output;
    vm::Interpreter loopVm(state, std::cin, output);
    loopVm.run(loop);
    assert(output.str() == "32\n");

    vm::VmState memoryState;
    vm::Program memory = vm::Loader::parseText(R"(
        MOV r0, 42
        STORE r0, [100]
        LOAD r1, [100]
        CMP r1, 42
        JZ ok
        PRINT 0
        HALT
        ok:
        PRINT r1
        HALT
    )");
    std::ostringstream memoryOutput;
    vm::Interpreter memoryVm(memoryState, std::cin, memoryOutput);
    memoryVm.run(memory);
    assert(memoryOutput.str() == "42\n");

    vm::VmState ioState;
    vm::Program io = vm::Loader::parseText("INPUT r0\nADD r0, 8\nPRINT r0\nHALT\n");
    std::istringstream input("34");
    std::ostringstream ioOutput;
    vm::Interpreter ioVm(ioState, input, ioOutput);
    ioVm.run(io);
    assert(ioOutput.str() == "42\n");
}
