#include "core/assembler.hpp"
#include "core/interpreter.hpp"
#include "runtime/vm_state.hpp"
#include "tools/profiler.hpp"

#include <cassert>
#include <iostream>
#include <sstream>

int main() {
    // 1. Instrumentation mode on fib.vm identifies 'fib' as hot label & produces valid JSON
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/tests/programs/fib.vm");
        vm::VmState state;
        std::ostringstream out;
        vm::Profiler profiler(prog, vm::Profiler::Mode::Instrumentation);
        vm::Interpreter vm(state, std::cin, out, nullptr, nullptr, &profiler);
        vm.run(prog);

        assert(out.str() == "55\n");
        assert(profiler.hotLabel() == "fib");
        const auto profiles = profiler.results();
        bool checkedRecursiveTiming = false;
        for (const auto& function : profiles) {
            if (function.label == "fib") {
                assert(function.selfNs < function.inclusiveNs);
                assert(function.selfSteps < function.inclusiveSteps);
                assert(function.callCount > 1);
                checkedRecursiveTiming = true;
            }
        }
        assert(checkedRecursiveTiming);

        const std::string json = profiler.formatJson();
        assert(json.find("\"mode\": \"instrument\"") != std::string::npos);
        assert(json.find("\"label\": \"fib\"") != std::string::npos);
        assert(json.find("\"functions\": [") != std::string::npos);
    }

    // 2. A disabled profiler does not change program behavior.
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/examples/loop.vm");
        vm::VmState state;
        std::ostringstream out;
        vm::Interpreter vm(state, std::cin, out, nullptr, nullptr, nullptr);
        vm.run(prog);
        assert(out.str() == "32\n");
    }

    // 3. Instrumentation + deterministic mode produces byte-identical JSON across runs
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/examples/loop.vm");
        auto runDet = [&]() {
            vm::VmState state;
            std::ostringstream out;
            vm::Profiler profiler(prog, vm::Profiler::Mode::Instrumentation, 1, true);
            vm::Interpreter vm(state, std::cin, out, nullptr, nullptr, &profiler);
            vm.run(prog);
            assert(out.str() == "32\n");
            return profiler.formatJson();
        };
        const std::string j1 = runDet();
        const std::string j2 = runDet();
        assert(j1 == j2);
        assert(j1.find("load_time_ns") == std::string::npos);
    }

    return 0;
}
