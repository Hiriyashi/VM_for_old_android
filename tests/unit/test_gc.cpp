#include "core/assembler.hpp"
#include "core/error.hpp"
#include "core/interpreter.hpp"
#include "core/verifier.hpp"
#include "runtime/vm_state.hpp"
#include "runtime/stack.hpp"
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

    // 4. Data-stack and local-slot references are roots, then reclaimed after removal.
    {
        vm::Heap heap(512);
        vm::ObjectRegistry registry;
        const auto classId = registry.registerClass(vm::ClassMeta{.name = "Rooted"});
        vm::ObjectHeader* stackRoot = registry.allocateInstance(heap, classId);
        vm::ObjectHeader* localRoot = registry.allocateInstance(heap, classId);
        vm::VmState state;
        vm::HandleTable handles;
        vm::FrameStack frames;
        vm::Stack dataStack;
        vm::StackMapTable maps;
        maps.emplace(3, vm::StackMapEntry{3, 0, 0, false});
        vm::GarbageCollector gc;

        dataStack.push(reinterpret_cast<std::int64_t>(stackRoot));
        frames.enter(0, "root_test", 1);
        frames.setLocal(0, reinterpret_cast<std::int64_t>(localRoot));
        assert(gc.collect(heap, registry, state, maps, 3, handles, frames, dataStack) == 0);
        assert(registry.isLiveObject(reinterpret_cast<std::int64_t>(stackRoot)));
        assert(registry.isLiveObject(reinterpret_cast<std::int64_t>(localRoot)));

        dataStack.pop();
        frames.leave();
        assert(gc.collect(heap, registry, state, maps, 3, handles, frames, dataStack) == 2);
        assert(heap.stats().usedBytes == 0);
    }

    // 5. Registers are conservatively scanned even when refMask is incomplete.
    {
        vm::Heap heap(256);
        vm::ObjectRegistry registry;
        const auto classId = registry.registerClass(vm::ClassMeta{.name = "RegisterRoot"});
        vm::ObjectHeader* root = registry.allocateInstance(heap, classId);
        vm::VmState state;
        state.r(7) = reinterpret_cast<std::int64_t>(root);
        vm::HandleTable handles;
        vm::FrameStack frames;
        vm::Stack dataStack;
        vm::StackMapTable maps;
        maps.emplace(1, vm::StackMapEntry{1, 0, 0, false});
        vm::GarbageCollector gc;
        assert(gc.collect(heap, registry, state, maps, 1, handles, frames, dataStack) == 0);
        assert(registry.isLiveObject(state.r(7)));
    }

    // 6. A step-triggered collection waits for the next verified safepoint.
    {
        vm::Program prog = vm::Assembler::assembleText(
            ".class Box\n"
            "    .field value\n"
            ".endclass\n"
            ".entry main\n"
            "main:\n"
            "    NEW r0, 0\n"
            "    MOV r0, 0\n"
            "    NEW r1, 0\n"
            "    HALT\n");
        vm::Verifier::verifyOrThrow(prog);
        vm::VmState state;
        vm::Interpreter vm(state);
        vm.setAutoGc(false);
        vm.setGcAfterSteps(2);
        vm.run(prog);

        assert(vm.gc().stats().collections == 1);
        assert(vm.gc().stats().reclaimedObjects == 1);
        assert(vm.heap().stats().objectCount == 1);
        assert(state.r(1) != 0);
    }

    return 0;
}
