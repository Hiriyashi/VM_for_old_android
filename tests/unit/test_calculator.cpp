#include "core/assembler.hpp"
#include "core/interpreter.hpp"
#include "runtime/vm_state.hpp"

#include <cassert>
#include <sstream>

int main() {
    vm::Program program = vm::Assembler::assembleFile(SOURCE_DIR "/examples/calculator.vm");
    std::istringstream input("1 17 25 4 20 5 4 1 0 0");
    std::ostringstream output;
    vm::VmState state;
    vm::Interpreter interpreter(state, input, output);
    interpreter.run(program);

    assert(output.str().find("42\n") != std::string::npos);
    assert(output.str().find("4\n") != std::string::npos);
    assert(output.str().find("-999\n") != std::string::npos);
    assert(state.halted);
    return 0;
}
