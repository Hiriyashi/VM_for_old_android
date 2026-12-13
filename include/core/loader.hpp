#pragma once

#include "core/isa.hpp"
#include "runtime/vm_state.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace vm {

struct Program {
    std::vector<Instruction> instructions;
    std::unordered_map<std::string, std::size_t> labels;
    std::unordered_map<std::string, std::int64_t> symbols;
    std::size_t entry = 0;
    std::string entryLabel;
    std::string sourceFile;
};

class Loader {
public:
    [[nodiscard]] static Program loadFromFile(const std::string& path);
    [[nodiscard]] static Program parseText(const std::string& text, const std::string& sourceFile = {});
};

}
