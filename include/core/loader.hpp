#pragma once

#include "core/isa.hpp"
#include "runtime/object_model.hpp"
#include "runtime/vm_state.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace vm {

struct FunctionMeta {
    std::string name;
    std::size_t startPc = 0;
    std::size_t endPc = 0;
    std::size_t localCount = 0;
    bool closed = false;
};

struct StackMapEntry {
    std::size_t pc = 0;
    std::uint64_t liveRegisterMask = 0;
    std::uint64_t refMask = 0;
    bool isBackEdge = false;
};

using StackMapTable = std::unordered_map<std::size_t, StackMapEntry>;

struct Program {
    std::vector<Instruction> instructions;
    std::unordered_map<std::string, std::size_t> labels;
    std::unordered_map<std::string, std::int64_t> symbols;
    std::unordered_map<std::string, std::size_t> symbolLines;
    std::vector<FunctionMeta> functions;
    std::vector<ClassMeta> classes;
    StackMapTable stackMaps;
    std::size_t entry = 0;
    std::string entryLabel;
    std::string sourceFile;

    [[nodiscard]] const StackMapTable& getStackMaps() const noexcept { return stackMaps; }
};

class Loader {
public:
    [[nodiscard]] static Program loadFromFile(const std::string& path);
    [[nodiscard]] static Program parseText(const std::string& text, const std::string& sourceFile = {});
};

}
