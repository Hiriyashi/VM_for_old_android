#pragma once

#include "core/loader.hpp"

#include <string>

namespace vm {

struct AssembleOptions {
    bool strict = false;
};

class Assembler {
public:
    [[nodiscard]] static Program assembleFile(const std::string& path,
                                              AssembleOptions options = {});
    [[nodiscard]] static Program assembleText(const std::string& text,
                                              AssembleOptions options = {});
};

}
