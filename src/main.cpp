#include "core/assembler.hpp"
#include "core/disassembler.hpp"
#include "core/interpreter.hpp"
#include "core/loader.hpp"
#include "runtime/vm_state.hpp"
#include "tools/tracer.hpp"

#include <fstream>
#include <iostream>
#include <string>

namespace {

void printUsage() {
    std::cerr << "Usage:\n"
              << "  vm_exec [--trace] <program.vm>\n"
              << "  vm_exec --assemble <source.asm> [output.asm]\n"
              << "  vm_exec --disassemble <program.vm>\n";
}

}

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "--assemble") {
        if (argc < 3 || argc > 4) {
            printUsage();
            return 1;
        }
        try {
            const std::string listing = vm::Disassembler::disassemble(
                vm::Assembler::assembleFile(argv[2]));
            if (argc == 4) {
                std::ofstream output(argv[3]);
                if (!output) throw std::runtime_error("cannot open output file: " + std::string(argv[3]));
                output << listing;
                if (!output) throw std::runtime_error("failed to write output file: " + std::string(argv[3]));
            } else {
                std::cout << listing;
            }
            return 0;
        } catch (const std::exception& error) {
            std::cerr << "VM error: " << error.what() << '\n';
            return 1;
        }
    }
    if (argc == 3 && std::string(argv[1]) == "--disassemble") {
        try {
            std::cout << vm::Disassembler::disassemble(vm::Assembler::assembleFile(argv[2]));
            return 0;
        } catch (const std::exception& error) {
            std::cerr << "VM error: " << error.what() << '\n';
            return 1;
        }
    }

    bool traceEnabled = false;
    const char* programPath = nullptr;
    if (argc == 2) {
        programPath = argv[1];
    } else if (argc == 3 && std::string(argv[1]) == "--trace") {
        traceEnabled = true;
        programPath = argv[2];
    } else {
        printUsage();
        return 1;
    }

    try {
        vm::Program program = vm::Assembler::assembleFile(programPath);
        vm::VmState state;
        state.symbols = program.symbols;
        vm::Tracer tracer;
        vm::Interpreter interpreter(state, std::cin, std::cout, traceEnabled ? &tracer : nullptr);
        interpreter.run(program);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "VM error: " << error.what() << '\n';
        return 1;
    }
}
