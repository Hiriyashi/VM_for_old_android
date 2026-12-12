#include "core/interpreter.hpp"
#include "core/loader.hpp"
#include "runtime/vm_state.hpp"

#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: vm_exec <program.vm>\n";
        return 1;
    }

    try {
        vm::Program program = vm::Loader::loadFromFile(argv[1]);
        vm::VmState state;
        state.symbols = program.symbols;
        vm::Interpreter interpreter(state);
        interpreter.run(program);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "VM error: " << error.what() << '\n';
        return 1;
    }
}
