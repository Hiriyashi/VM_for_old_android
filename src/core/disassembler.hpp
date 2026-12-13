#pragma once

#include "core/loader.hpp"

#include <string>

namespace vm {

class Disassembler {
public:
    [[nodiscard]] static std::string disassemble(const Program& program);
    [[nodiscard]] static std::string formatInstruction(const Instruction& instruction);
};

}
