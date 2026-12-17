#include "core/loader.hpp"
#include "core/verifier.hpp"

#include <cassert>
#include <string>
#include <vector>

int main() {
    // 1. All valid examples and Stage 2 demos pass verification and produce stack maps
    const std::vector<std::string> goodFiles = {
        SOURCE_DIR "/examples/loop.vm",
        SOURCE_DIR "/examples/functions.vm",
        SOURCE_DIR "/examples/input.vm",
        SOURCE_DIR "/tests/programs/fib.vm",
        SOURCE_DIR "/tests/programs/call_chain.vm",
        SOURCE_DIR "/tests/programs/enter_leave.vm"
    };
    for (const std::string& path : goodFiles) {
        vm::Program prog = vm::Loader::loadFromFile(path);
        vm::VerifierResult res = vm::Verifier::verify(prog);
        assert(res.ok);
        assert(!res.error.has_value());
    }

    // Check stack maps at CALL and backward branch in loop.vm and fib.vm
    {
        vm::Program loop = vm::Loader::loadFromFile(SOURCE_DIR "/examples/loop.vm");
        vm::VerifierResult res = vm::Verifier::verify(loop);
        assert(res.ok);
        bool hasBackEdge = false;
        for (const auto& [pc, entry] : res.stackMaps) {
            (void)pc;
            if (entry.isBackEdge) hasBackEdge = true;
        }
        assert(hasBackEdge);

        vm::Program fib = vm::Loader::loadFromFile(SOURCE_DIR "/tests/programs/fib.vm");
        vm::VerifierResult fibRes = vm::Verifier::verify(fib);
        assert(fibRes.ok);
        assert(!fibRes.stackMaps.empty());
    }

    // 2. Bad programs rejected with expected error codes
    struct BadCase {
        const char* path;
        vm::ErrorCode code;
    };
    const std::vector<BadCase> badCases = {
        {SOURCE_DIR "/tests/programs/bad/missing_entry.vm", vm::ErrorCode::UnknownLabelOrSymbol},
        {SOURCE_DIR "/tests/programs/bad/unknown_label.vm", vm::ErrorCode::UnknownLabelOrSymbol},
        {SOURCE_DIR "/tests/programs/bad/wrong_operand_count.vm", vm::ErrorCode::InvalidOperandCount},
        {SOURCE_DIR "/tests/programs/bad/bad_register.vm", vm::ErrorCode::RegisterOutOfRange},
        {SOURCE_DIR "/tests/programs/bad/memory_out_of_range.vm", vm::ErrorCode::MemoryOutOfRange},
        {SOURCE_DIR "/tests/programs/bad/undefined_word.vm", vm::ErrorCode::UndefinedWord},
        {SOURCE_DIR "/tests/programs/bad/ret_without_call.vm", vm::ErrorCode::CfgCallDepthError},
        {SOURCE_DIR "/tests/programs/bad/leave_without_enter.vm", vm::ErrorCode::CfgFrameDepthError},
    };
    for (const auto& bc : badCases) {
        vm::Program prog = vm::Loader::loadFromFile(bc.path);
        vm::VerifierResult res = vm::Verifier::verify(prog);
        assert(!res.ok);
        assert(res.error.has_value());
        assert(res.error->code == bc.code);
        assert(!res.error->file.empty());
    }

    // Object operand shapes, frame sizes, and register-indirect memory are checked too.
    {
        const std::vector<std::pair<std::string, vm::ErrorCode>> badOperands = {
            {"NEW r0, 0\nGETF 1, r0, 0\nHALT\n", vm::ErrorCode::InvalidOperandType},
            {"ENTER -1\nHALT\n", vm::ErrorCode::InvalidFrameSize},
            {"LOAD r0, [r20]\nHALT\n", vm::ErrorCode::RegisterOutOfRange},
        };
        for (const auto& [text, expected] : badOperands) {
            const vm::VerifierResult checked = vm::Verifier::verify(vm::Loader::parseText(text));
            assert(!checked.ok);
            assert(checked.error.has_value());
            assert(checked.error->code == expected);
        }
    }

    // 3. Unreachable code produces warning (not error) with W1001/W1002
    {
        vm::Program p1 = vm::Loader::loadFromFile(SOURCE_DIR "/tests/programs/bad/unreachable_after_halt.vm");
        vm::VerifierResult r1 = vm::Verifier::verify(p1);
        assert(r1.ok);
        assert(!r1.warnings.empty());
        assert(r1.warnings[0].code == "W1001");
        assert(r1.warnings[0].line == 4);

        vm::Program p2 = vm::Loader::loadFromFile(SOURCE_DIR "/tests/programs/bad/dead_code_after_jmp.vm");
        vm::VerifierResult r2 = vm::Verifier::verify(p2);
        assert(r2.ok);
        assert(!r2.warnings.empty());
        assert(r2.warnings[0].code == "W1002");
        assert(r2.warnings[0].line == 4);
    }

    return 0;
}
