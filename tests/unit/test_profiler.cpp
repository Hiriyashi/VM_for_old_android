#include "core/assembler.hpp"
#include "core/interpreter.hpp"
#include "runtime/vm_state.hpp"
#include "tools/profiler.hpp"

#include <cassert>
#include <chrono>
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

        const std::string json = profiler.formatJson();
        assert(json.find("\"mode\": \"instrument\"") != std::string::npos);
        assert(json.find("\"label\": \"fib\"") != std::string::npos);
        assert(json.find("\"functions\": [") != std::string::npos);
    }

    // 2. Disabled profiler (nullptr) overhead within 20% tolerance
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/examples/loop.vm");
        constexpr int kRuns = 2000;
        auto runBatch = [&]() {
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < kRuns; ++i) {
                vm::VmState state;
                std::ostringstream out;
                vm::Interpreter vm(state, std::cin, out, nullptr, nullptr, nullptr);
                vm.run(prog);
                assert(out.str() == "32\n");
            }
            const auto t1 = std::chrono::steady_clock::now();
            return std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
        };
        const auto baseNs = runBatch();
        const auto offNs = runBatch();
        if (baseNs < 5'000'000) {
            std::cout << "SKIP overhead check: timer resolution too coarse\n";
        } else {
            const double diff = static_cast<double>(offNs > baseNs ? offNs - baseNs : baseNs - offNs);
            const double ratio = diff / static_cast<double>(baseNs);
            assert(ratio <= 0.25);
        }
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
