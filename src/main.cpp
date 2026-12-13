#include "core/assembler.hpp"
#include "core/disassembler.hpp"
#include "core/interpreter.hpp"
#include "core/loader.hpp"
#include "core/verifier.hpp"
#include "runtime/vm_state.hpp"
#include "tools/debugger.hpp"
#include "tools/profiler.hpp"
#include "tools/tracer.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>

namespace {

void printUsage() {
    std::cerr << "Usage:\n"
              << "  vm_exec [--trace] [--verify] [--debug | --debug-script <file>]\n"
              << "          [--profile[=sampling|instrument]] [--profile-out <file>] <program.vm>\n"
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
    if (argc == 3 && std::string(argv[1]) == "--dump-stack-maps") {
        try {
            vm::Program program = vm::Loader::loadFromFile(argv[2]);
            vm::Verifier::verifyOrThrow(program);
            const auto& maps = program.getStackMaps();
            std::vector<vm::StackMapEntry> entries;
            entries.reserve(maps.size());
            for (const auto& [pc, entry] : maps) {
                (void)pc;
                entries.push_back(entry);
            }
            std::sort(entries.begin(), entries.end(),
                      [](const vm::StackMapEntry& a, const vm::StackMapEntry& b) {
                          return a.pc < b.pc;
                      });
            for (const auto& e : entries) {
                std::cout << "pc=" << e.pc
                          << " liveMask=0x" << std::hex << e.liveRegisterMask << std::dec
                          << " isBackEdge=" << (e.isBackEdge ? "true" : "false")
                          << " refMask=0x" << std::hex << e.refMask << std::dec << '\n';
            }
            return 0;
        } catch (const std::exception& error) {
            std::cerr << "VM error: " << error.what() << '\n';
            return 1;
        }
    }

    bool traceEnabled = envTraceEnabled();
    bool verifyEnabled = false;
    bool debugEnabled = false;
    std::string debugScriptPath;
    bool profileEnabled = false;
    bool profileDeterministic = false;
    bool heapStatsEnabled = false;
    bool noAutoGc = (std::getenv("WVM_NO_AUTO_GC") != nullptr &&
                     std::string(std::getenv("WVM_NO_AUTO_GC")) == "1");
    std::optional<std::int64_t> gcAtPc;
    std::optional<std::size_t> gcAfter;
    vm::Profiler::Mode profileMode = vm::Profiler::Mode::Sampling;
    std::string profileOutPath;
    const char* programPath = nullptr;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--trace") {
            traceEnabled = true;
        } else if (arg == "--verify") {
            verifyEnabled = true;
        } else if (arg == "--debug") {
            debugEnabled = true;
        } else if (arg == "--debug-script") {
            if (i + 1 >= argc) {
                printUsage();
                return 1;
            }
            debugEnabled = true;
            debugScriptPath = argv[++i];
        } else if (arg == "--profile" || arg == "--profile=sampling") {
            profileEnabled = true;
            profileMode = vm::Profiler::Mode::Sampling;
        } else if (arg == "--profile=off") {
            profileEnabled = false;
        } else if (arg == "--profile=instrument") {
            profileEnabled = true;
            profileMode = vm::Profiler::Mode::Instrumentation;
        } else if (arg == "--profile-deterministic") {
            profileDeterministic = true;
        } else if (arg == "--heap-stats") {
            heapStatsEnabled = true;
        } else if (arg == "--no-auto-gc") {
            noAutoGc = true;
        } else if (arg == "--gc-at-pc") {
            if (i + 1 >= argc) { printUsage(); return 1; }
            gcAtPc = std::stoll(argv[++i]);
        } else if (arg == "--gc-after") {
            if (i + 1 >= argc) { printUsage(); return 1; }
            gcAfter = std::stoull(argv[++i]);
        } else if (arg == "--profile-out") {
            if (i + 1 >= argc) {
                printUsage();
                return 1;
            }
            profileEnabled = true;
            profileOutPath = argv[++i];
        } else if (!arg.empty() && arg[0] == '-') {
            printUsage();
            return 1;
        } else if (programPath == nullptr) {
            programPath = argv[i];
        } else {
            printUsage();
            return 1;
        }
    }

    if (programPath == nullptr) {
        printUsage();
        return 1;
    }

    try {
        const auto loadStart = std::chrono::steady_clock::now();
        vm::Program program = vm::Loader::loadFromFile(programPath);
        const auto loadEnd = std::chrono::steady_clock::now();
        const auto loadNs = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(loadEnd - loadStart).count());

        std::uint64_t verifyNs = 0;
        if (verifyEnabled) {
            const auto verifyStart = std::chrono::steady_clock::now();
            vm::VerifierResult vres = vm::Verifier::verify(program);
            if (!vres.ok) {
                throw vm::VmError(*vres.error);
            }
            for (const auto& w : vres.warnings) {
                std::cerr << "warning: [" << w.code << "] " << w.message
                          << " (file=" << program.sourceFile
                          << ", pc=" << w.pc
                          << ", line=" << w.line
                          << ", col=" << w.column << ")\n";
            }
            program.stackMaps = std::move(vres.stackMaps);
            const auto verifyEnd = std::chrono::steady_clock::now();
            verifyNs = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(verifyEnd - verifyStart).count());
        } else {
            program = vm::Assembler::assembleFile(programPath);
        }

        vm::VmState state;
        state.symbols = program.symbols;
        vm::Tracer tracer;
        std::unique_ptr<std::ifstream> scriptStream;
        std::unique_ptr<vm::Debugger> debugger;
        if (debugEnabled) {
            if (!debugScriptPath.empty()) {
                scriptStream = std::make_unique<std::ifstream>(debugScriptPath);
                if (!*scriptStream) {
                    throw std::runtime_error("cannot open debug script: " + debugScriptPath);
                }
                debugger = std::make_unique<vm::Debugger>(
                    *scriptStream, std::cout, false, traceEnabled ? &tracer : nullptr);
            } else {
                debugger = std::make_unique<vm::Debugger>(
                    std::cin, std::cout, true, traceEnabled ? &tracer : nullptr);
            }
        }

        std::unique_ptr<vm::Profiler> profiler;
        if (profileEnabled) {
            profiler = std::make_unique<vm::Profiler>(program, profileMode, 1, profileDeterministic);
            profiler->setLoadTimeNs(loadNs);
            profiler->setVerifyTimeNs(verifyNs);
        }

        vm::Interpreter interpreter(state, std::cin, std::cout,
                                    traceEnabled ? &tracer : nullptr,
                                    debugger.get(),
                                    profiler.get());
        interpreter.setGcAtPc(gcAtPc);
        interpreter.setGcAfterSteps(gcAfter);
        interpreter.setAutoGc(!noAutoGc);
        const bool needsStackMaps = gcAtPc.has_value() || gcAfter.has_value() ||
            std::any_of(program.instructions.begin(), program.instructions.end(),
                        [](const vm::Instruction& inst) {
                            return inst.opcode == vm::Opcode::Gc ||
                                   inst.opcode == vm::Opcode::New ||
                                   inst.opcode == vm::Opcode::NewArr;
                        });
        if (needsStackMaps && program.stackMaps.empty()) {
            vm::Verifier::verifyOrThrow(program);
        }
        interpreter.run(program);

        if (heapStatsEnabled) {
            const auto hs = interpreter.heap().stats();
            const auto gs = interpreter.gc().stats();
            std::cout << "heap_used=" << hs.usedBytes
                      << " heap_free=" << hs.freeBytes
                      << " heap_peak=" << hs.peakBytes
                      << " heap_objects=" << hs.objectCount
                      << " gc_collections=" << gs.collections
                      << " gc_reclaimed=" << gs.reclaimedObjects << '\n';
        }

        if (profiler) {
            if (!profileOutPath.empty()) {
                std::ofstream out(profileOutPath);
                if (!out) throw std::runtime_error("cannot open profile output: " + profileOutPath);
                out << profiler->formatJson();
            } else {
                std::cerr << profiler->formatSummary();
            }
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "VM error: " << error.what() << '\n';
        return 1;
    }
}
