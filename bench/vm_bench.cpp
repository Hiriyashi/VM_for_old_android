#include "core/assembler.hpp"
#include "core/interpreter.hpp"
#include "core/verifier.hpp"
#include "runtime/vm_state.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

class NullBuffer final : public std::streambuf {
protected:
    int overflow(int value) override { return value; }
};

struct Benchmark {
    std::string name;
    vm::Program program;
    std::string expectedOutput;
};

std::string svgEscape(const std::string& value) {
    std::string escaped;
    for (char c : value) {
        switch (c) {
            case '&': escaped += "&amp;"; break;
            case '<': escaped += "&lt;"; break;
            case '>': escaped += "&gt;"; break;
            default: escaped += c; break;
        }
    }
    return escaped;
}

std::size_t parsePositive(const char* text) {
    const std::string value(text);
    if (value.empty() || !std::all_of(value.begin(), value.end(), [](unsigned char c) {
            return c >= '0' && c <= '9';
        })) {
        throw std::invalid_argument("iterations must be a positive integer");
    }
    std::size_t parsed = 0;
    const auto result = std::stoull(value, &parsed);
    if (parsed != value.size() || result == 0 ||
        result > std::numeric_limits<std::size_t>::max()) {
        throw std::invalid_argument("iterations must be a positive integer");
    }
    return static_cast<std::size_t>(result);
}

}

int main(int argc, char** argv) {
    try {
        const std::size_t iterations = argc >= 2 ? parsePositive(argv[1]) : 5;
        const std::filesystem::path outputDir = argc >= 3 ? argv[2] : "bench/results";
        if (argc > 3) {
            throw std::invalid_argument("Usage: vm_bench [iterations] [output-directory]");
        }

        std::vector<Benchmark> benchmarks;
        benchmarks.push_back({"loop_10000", vm::Assembler::assembleText(R"(
            MOV r0, 0
            MOV r1, 10000
        loop:
            ADD r0, 1
            SUB r1, 1
            CMP r1, 0
            JG loop
            PRINT r0
            HALT
        )"), "10000\n"});
        benchmarks.push_back({"recursive_fib_18", vm::Assembler::assembleText(R"(
            .entry main
        main:
            MOV r0, 18
            CALL fib
            PRINT r0
            HALT
        fib:
            CMP r0, 1
            JLE base
            PUSH r0
            SUB r0, 1
            CALL fib
            MOV r2, r0
            POP r0
            PUSH r2
            PUSH r0
            SUB r0, 2
            CALL fib
            MOV r3, r0
            POP r0
            POP r2
            ADD r0, r2, r3
            RET
        base:
            RET
        )"), "2584\n"});
        benchmarks.push_back({"heap_gc_25000", vm::Assembler::assembleText(R"(
            .class Cell
                .field value
            .endclass
            MOV r1, 25000
        loop:
            NEW r0, 0
            MOV r0, 0
            GC
            SUB r1, 1
            CMP r1, 0
            JG loop
            PRINT r1
            HALT
        )"), "0\n"});

        NullBuffer nullBuffer;
        std::ostream nullOutput(&nullBuffer);
        std::istringstream noInput;
        std::vector<std::pair<std::string, double>> measurements;
        for (auto& benchmark : benchmarks) {
            vm::Verifier::verifyOrThrow(benchmark.program);
            {
                vm::VmState state;
                std::ostringstream validationOutput;
                vm::Interpreter interpreter(state, noInput, validationOutput);
                interpreter.run(benchmark.program);
                if (validationOutput.str() != benchmark.expectedOutput) {
                    throw std::runtime_error("correctness check failed for " + benchmark.name);
                }
            }
            const auto start = std::chrono::steady_clock::now();
            for (std::size_t run = 0; run < iterations; ++run) {
                vm::VmState state;
                vm::Interpreter interpreter(state, noInput, nullOutput);
                interpreter.run(benchmark.program);
            }
            const auto end = std::chrono::steady_clock::now();
            const auto totalNs = std::chrono::duration_cast<std::chrono::nanoseconds>(
                end - start).count();
            measurements.emplace_back(benchmark.name,
                static_cast<double>(totalNs) / static_cast<double>(iterations));
        }

        std::filesystem::create_directories(outputDir);
        const auto csvPath = outputDir / "runtime.csv";
        std::ofstream csv(csvPath);
        if (!csv) throw std::runtime_error("cannot open " + csvPath.string());
        csv << "workload,iterations,ns_per_run,build_type\n";
        for (const auto& [name, nsPerRun] : measurements) {
            csv << name << ',' << iterations << ','
                << static_cast<std::uint64_t>(nsPerRun) << ','
#ifdef WVM_BUILD_TYPE
                << WVM_BUILD_TYPE
#else
                << "unknown"
#endif
                << '\n';
        }
        if (!csv) throw std::runtime_error("failed to write " + csvPath.string());

        const auto svgPath = outputDir / "runtime.svg";
        std::ofstream svg(svgPath);
        if (!svg) throw std::runtime_error("cannot open " + svgPath.string());
        constexpr int width = 1100;
        constexpr int left = 210;
        constexpr int chartWidth = 720;
        const int rowHeight = 58;
        const int height = 100 + rowHeight * static_cast<int>(measurements.size());
        double maximum = 1.0;
        for (const auto& entry : measurements) maximum = std::max(maximum, entry.second);
        svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width
            << "\" height=\"" << height << "\" viewBox=\"0 0 " << width << ' '
            << height << "\">\n"
            << "<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n"
            << "<text x=\"24\" y=\"36\" font-family=\"sans-serif\" font-size=\"22\" "
               "font-weight=\"bold\">CustomVM benchmark: average run time</text>\n"
            << "<text x=\"24\" y=\"62\" font-family=\"sans-serif\" font-size=\"13\" "
               "fill=\"#555\">Lower is better; " << iterations
            << " run(s) per workload; build type: "
#ifdef WVM_BUILD_TYPE
            << WVM_BUILD_TYPE
#else
            << "unknown"
#endif
            << ". Results depend on host.</text>\n";
        for (std::size_t i = 0; i < measurements.size(); ++i) {
            const auto& [name, nsPerRun] = measurements[i];
            const int y = 90 + static_cast<int>(i) * rowHeight;
            const double fraction = nsPerRun / maximum;
            const int barWidth = static_cast<int>(fraction * chartWidth);
            svg << "<text x=\"24\" y=\"" << y + 23
                << "\" font-family=\"monospace\" font-size=\"14\">"
                << svgEscape(name) << "</text>\n"
                << "<rect x=\"" << left << "\" y=\"" << y << "\" width=\""
                << barWidth << "\" height=\"30\" rx=\"4\" fill=\"#3b82f6\"/>\n"
                << "<text x=\"" << left + barWidth + 8 << "\" y=\"" << y + 21
                << "\" font-family=\"monospace\" font-size=\"13\">"
                << static_cast<std::uint64_t>(nsPerRun) << " ns</text>\n";
        }
        svg << "</svg>\n";
        if (!svg) throw std::runtime_error("failed to write " + svgPath.string());

        std::cout << "Wrote " << csvPath << " and " << svgPath << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "vm_bench: " << error.what() << '\n';
        return 1;
    }
}
