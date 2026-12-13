#include "core/assembler.hpp"
#include "core/disassembler.hpp"
#include "core/interpreter.hpp"
#include "core/loader.hpp"
#include "runtime/vm_state.hpp"
#include "tools/tracer.hpp"

#include <cassert>
#include <sstream>
#include <stdexcept>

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

    vm::Program functions = vm::Assembler::assembleText(R"(
        .entry start
        .word ANSWER 0x2a
    start:
        MOV r0, ANSWER
        CALL twice
        PRINT r0
        HALT
    twice:
        MUL r0, 2
        CALL increment
        RET
    increment:
        ADD r0, 1
        RET
    )");
    std::ostringstream functionOutput;
    std::ostringstream traceOutput;
    vm::VmState functionState;
    vm::Tracer tracer(traceOutput);
    vm::Interpreter functionVm(functionState, std::cin, functionOutput, &tracer);
    functionVm.run(functions);
    assert(functionOutput.str() == "85\n");
    assert(traceOutput.str().find("CALL twice") != std::string::npos);
    assert(traceOutput.str().find("r15=0") != std::string::npos);

    const std::string listing = vm::Disassembler::disassemble(functions);
    vm::Program roundTrip = vm::Assembler::assembleText(listing);
    std::ostringstream roundTripOutput;
    vm::VmState roundTripState;
    vm::Interpreter roundTripVm(roundTripState, std::cin, roundTripOutput);
    roundTripVm.run(roundTrip);
    assert(roundTripOutput.str() == functionOutput.str());

    vm::Program indirectMemory = vm::Assembler::assembleText(
        ".word ADDRESS 12\nMOV r0, 12\nMOV r1, 42\nSTORE r1, [r0]\nLOAD r2, [ADDRESS]\nPRINT r2\nHALT\n");
    std::ostringstream memoryRegisterOutput;
    vm::VmState memoryRegisterState;
    vm::Interpreter memoryRegisterVm(memoryRegisterState, std::cin, memoryRegisterOutput);
    memoryRegisterVm.run(indirectMemory);
    assert(memoryRegisterOutput.str() == "42\n");

    vm::Program prefixedIntegers = vm::Assembler::assembleText(
        ".word OCTAL 0o10\nMOV r0, OCTAL\nPRINT r0\nPRINT 0b10\nHALT\n");
    std::ostringstream prefixedIntegerOutput;
    vm::VmState prefixedIntegerState;
    vm::Interpreter prefixedIntegerVm(prefixedIntegerState, std::cin, prefixedIntegerOutput);
    prefixedIntegerVm.run(prefixedIntegers);
    assert(prefixedIntegerOutput.str() == "8\n2\n");

    bool rejectedInvalidCall = false;
    try {
        (void)vm::Assembler::assembleText("CALL missing\nHALT\n");
    } catch (const std::runtime_error&) {
        rejectedInvalidCall = true;
    }
    assert(rejectedInvalidCall);

    bool rejectedInvalidRegister = false;
    try {
        (void)vm::Assembler::assembleText("MOV r16, 1\nHALT\n");
    } catch (const std::runtime_error&) {
        rejectedInvalidRegister = true;
    }
    assert(rejectedInvalidRegister);

    bool rejectedTopLevelReturn = false;
    try {
        vm::Program invalidReturn = vm::Assembler::assembleText("RET\n");
        vm::VmState invalidReturnState;
        vm::Interpreter invalidReturnVm(invalidReturnState);
        invalidReturnVm.run(invalidReturn);
    } catch (const std::runtime_error&) {
        rejectedTopLevelReturn = true;
    }
    assert(rejectedTopLevelReturn);

    bool rejectedIntegerOverflow = false;
    try {
        vm::Program overflowing = vm::Assembler::assembleText(
            "MOV r0, 9223372036854775807\nADD r0, 1\nHALT\n");
        vm::VmState overflowingState;
        vm::Interpreter overflowingVm(overflowingState);
        overflowingVm.run(overflowing);
    } catch (const std::runtime_error&) {
        rejectedIntegerOverflow = true;
    }
    assert(rejectedIntegerOverflow);
}
