#pragma once

#include "core/loader.hpp"

#include <string>

namespace vm {

class Assembler {
public:
    [[nodiscard]] static Program assembleFile(const std::string& path);
    [[nodiscard]] static Program assembleText(const std::string& text);
};

}
