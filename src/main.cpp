#include "core/assembler.hpp"
#include "core/disassembler.hpp"
#include "core/interpreter.hpp"
#include "core/loader.hpp"
#include "runtime/vm_state.hpp"
#include "tools/tracer.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

namespace {

void printUsage() {
    std::cerr << "Usage:\n"
              << "  vm_exec [--trace] <program.vm>\n"
              << "  vm_exec --assemble [--strict] <source.asm> [output.asm]\n"
              << "  vm_exec --disassemble <program.vm>\n";
}

bool envTraceEnabled() {
    const char* val = std::getenv("WVM_TRACE");
    return val != nullptr && std::string(val) == "1";
}

} // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "--assemble") {
        vm::AssembleOptions options;
        int argIdx = 2;
        if (argIdx < argc && std::string(argv[argIdx]) == "--strict") {
            options.strict = true;
            ++argIdx;
        }
        if (argIdx >= argc || argc - argIdx > 2) {
            printUsage();
            return 1;
        }
        const char* inputPath = argv[argIdx];
        const char* outputPath = (argIdx + 1 < argc) ? argv[argIdx + 1] : nullptr;
        try {
            const std::string listing = vm::Disassembler::disassemble(
                vm::Assembler::assembleFile(inputPath, options));
            if (outputPath != nullptr) {
                std::ofstream output(outputPath);
                if (!output) throw std::runtime_error("cannot open output file: " + std::string(outputPath));
                output << listing;
                if (!output) throw std::runtime_error("failed to write output file: " + std::string(outputPath));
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

    bool traceEnabled = envTraceEnabled();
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
