#include "core/assembler.hpp"
#include "core/disassembler.hpp"
#include "core/error.hpp"

#include <cassert>

int main() {
    // 1. Assemble ENTER, LEAVE, CALLI and .func/.local/.endfunc
    {
        const std::string src = R"(
            .entry main
            .func main
            .local 2
                ENTER 2
                MOV r1, helper
                CALLI r1
                LEAVE
                HALT
            .endfunc
            helper:
                RET
        )";
        vm::Program p1 = vm::Assembler::assembleText(src);
        vm::Program p2 = vm::Assembler::assembleText(src);
        assert(p1.functions.size() == 1);
        assert(p1.functions[0].name == "main");
        assert(p1.functions[0].localCount == 2);
        assert(p1.functions[0].closed);

        // Determinism: identical input -> byte-identical output
        assert(vm::Disassembler::disassemble(p1) == vm::Disassembler::disassemble(p2));
    }

    // 2. Strict mode rejects statically out-of-range memory operand
    {
        const std::string badMem = "LOAD r0, [4096]\nHALT\n";
        // Non-strict allows it (deferred to runtime/verifier)
        (void)vm::Assembler::assembleText(badMem, vm::AssembleOptions{false});

        bool strictRejected = false;
        try {
            (void)vm::Assembler::assembleText(badMem, vm::AssembleOptions{true});
        } catch (const vm::VmError& err) {
            strictRejected = (err.code() == vm::ErrorCode::MemoryOutOfRange &&
                              err.info().line == 1 && err.info().column > 0);
        }
        assert(strictRejected);
    }

    // 3. Strict mode rejects unclosed .func
    {
        bool strictRejected = false;
        try {
            (void)vm::Assembler::assembleText(".func f\nHALT\n", vm::AssembleOptions{true});
        } catch (const vm::VmError& err) {
            strictRejected = (err.code() == vm::ErrorCode::InvalidDirective);
        }
        assert(strictRejected);
    }

    // 4. Error includes line and column
    {
        bool hasLineCol = false;
        try {
            (void)vm::Assembler::assembleText("    ADD r0, r16\nHALT\n");
        } catch (const vm::VmError& err) {
            hasLineCol = (err.code() == vm::ErrorCode::RegisterOutOfRange &&
                          err.info().line == 1 && err.info().column > 0);
        }
        assert(hasLineCol);
    }

    return 0;
}
