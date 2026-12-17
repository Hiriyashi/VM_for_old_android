#include "core/loader.hpp"
#include "core/verifier.hpp"

#include <cassert>

int main() {
    // 1. examples/functions.vm has a CALL site with live r0
    {
        vm::Program prog = vm::Loader::loadFromFile(SOURCE_DIR "/examples/functions.vm");
        vm::Verifier::verifyOrThrow(prog);
        const auto& maps = prog.getStackMaps();
        assert(!maps.empty());
        bool hasCallSite = false;
        for (const auto& [pc, entry] : maps) {
            (void)pc;
            if (!entry.isBackEdge && entry.liveRegisterMask != 0) {
                hasCallSite = true;
            }
        }
        assert(hasCallSite);
    }

    // 2. examples/loop.vm has a backward branch with non-zero liveMask
    {
        vm::Program prog = vm::Loader::loadFromFile(SOURCE_DIR "/examples/loop.vm");
        vm::Verifier::verifyOrThrow(prog);
        const auto& maps = prog.getStackMaps();
        bool hasBackEdge = false;
        for (const auto& [pc, entry] : maps) {
            (void)pc;
            if (entry.isBackEdge && entry.liveRegisterMask != 0) {
                hasBackEdge = true;
            }
        }
        assert(hasBackEdge);
    }

    // 3. tests/programs/fib.vm: entry count is deterministic across runs, refMask <= liveMask
    {
        vm::Program p1 = vm::Loader::loadFromFile(SOURCE_DIR "/tests/programs/fib.vm");
        vm::Program p2 = vm::Loader::loadFromFile(SOURCE_DIR "/tests/programs/fib.vm");
        vm::Verifier::verifyOrThrow(p1);
        vm::Verifier::verifyOrThrow(p2);
        assert(!p1.getStackMaps().empty());
        assert(p1.getStackMaps().size() == p2.getStackMaps().size());
        for (const auto& [pc, entry] : p1.getStackMaps()) {
            (void)pc;
            assert((entry.refMask & ~entry.liveRegisterMask) == 0);
            assert(entry.liveRegisterMask == 0xffff);
            assert(entry.refMask == 0xffff);
        }
    }

    // 4. tests/programs/gc_loop.vm: every GC safepoint (NEW, GC, back edge) has a StackMapEntry
    {
        vm::Program prog = vm::Loader::loadFromFile(SOURCE_DIR "/tests/programs/gc_loop.vm");
        vm::Verifier::verifyOrThrow(prog);
        const auto& maps = prog.getStackMaps();
        bool hasNonZeroRef = false;
        for (std::size_t pc = 0; pc < prog.instructions.size(); ++pc) {
            const auto op = prog.instructions[pc].opcode;
            if (op == vm::Opcode::New || op == vm::Opcode::NewArr ||
                op == vm::Opcode::Gc || op == vm::Opcode::Call ||
                op == vm::Opcode::CallIndirect) {
                assert(maps.count(pc) == 1);
            }
        }
        for (const auto& [pc, entry] : maps) {
            (void)pc;
            assert((entry.refMask & ~entry.liveRegisterMask) == 0);
            assert(entry.liveRegisterMask == 0xffff);
            assert(entry.refMask == 0xffff);
            if (entry.refMask != 0) hasNonZeroRef = true;
        }
        assert(hasNonZeroRef);
    }

    return 0;
}
