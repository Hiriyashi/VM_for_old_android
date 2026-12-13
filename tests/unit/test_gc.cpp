#include "core/assembler.hpp"
#include "core/error.hpp"
#include "core/interpreter.hpp"
#include "core/verifier.hpp"
#include "runtime/vm_state.hpp"
#include "tools/profiler.hpp"

#include <cassert>
#include <sstream>

int main() {
    // 1. objects.vm drops linked structure and reclaims memory via GC
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/tests/programs/objects.vm");
        vm::Verifier::verifyOrThrow(prog);
        vm::VmState state;
        std::ostringstream out;
        vm::Profiler profiler(prog, vm::Profiler::Mode::Instrumentation);
        vm::Interpreter vm(state, std::cin, out, nullptr, nullptr, &profiler);
        vm.setAutoGc(false);
        vm.run(prog);

        assert(out.str() == "10\n");
        assert(vm.gc().stats().collections == 1);
        assert(vm.gc().stats().reclaimedObjects == 2);
        assert(vm.heap().stats().objectCount == 0);
        assert(vm.heap().stats().usedBytes == 0);
        assert(profiler.formatJson().find("\"gc_pause_ns\":") != std::string::npos);
    }

    // 2. gc_loop.vm keeps pre-loop object alive across GC inside loop
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/tests/programs/gc_loop.vm");
        vm::Verifier::verifyOrThrow(prog);
        // Verify GC safepoint pc=6 (GC opcode) is recorded in stackMaps
        assert(prog.getStackMaps().count(6) == 1);
        assert((prog.getStackMaps().at(6).refMask & 0x1) != 0);

        vm::VmState state;
        std::ostringstream out;
        vm::Interpreter vm(state, std::cin, out);
        vm.setAutoGc(false);
        vm.run(prog);

        assert(out.str() == "42\n");
        assert(vm.gc().stats().collections == 5);
        assert(vm.gc().stats().reclaimedObjects == 5);
        assert(vm.heap().stats().objectCount == 1);
    }

    // 3. GC refuses to run without stack map (E4005 MissingStackMap)
    {
        vm::Program prog = vm::Assembler::assembleText("GC\nHALT\n");
        // Intentionally skip Verifier::verifyOrThrow so stackMaps is empty
        vm::VmState state;
        vm::Interpreter vm(state);
        bool caught = false;
        try {
            vm.run(prog);
        } catch (const vm::VmError& e) {
            caught = (e.code() == vm::ErrorCode::MissingStackMap);
        }
        assert(caught);
    }

    return 0;
}
