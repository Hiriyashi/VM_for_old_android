#include "core/assembler.hpp"
#include "core/interpreter.hpp"
#include "runtime/vm_state.hpp"
#include "tools/profiler.hpp"

#include <cassert>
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

    // 2. Disabled profiler (nullptr) runs loop.vm cleanly
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/examples/loop.vm");
        vm::VmState state;
        std::ostringstream out;
        vm::Interpreter vm(state, std::cin, out, nullptr, nullptr, nullptr);
        vm.run(prog);
        assert(out.str() == "32\n");
    }

    return 0;
}
