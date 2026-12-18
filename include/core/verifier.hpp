#pragma once

#include "core/error.hpp"
#include "core/loader.hpp"

#include <optional>
#include <string>
#include <vector>

namespace vm {

struct VerifierWarning {
    std::string code = "W1001";
    std::size_t pc = 0;
    std::size_t line = 0;
    std::size_t column = 0;
    std::string message;
};

struct VerifierResult {
    bool ok = false;
    StackMapTable stackMaps;
    std::vector<VerifierWarning> warnings;
    std::optional<ErrorInfo> error;
};

class Verifier {
public:
    // V11: hook for future module imports (no imports in Stage 3).
    using ImportResolver = bool (*)(const std::string& moduleName);

    [[nodiscard]] static VerifierResult verify(const Program& program,
                                               ImportResolver importHook = nullptr);
    static void verifyOrThrow(Program& program, ImportResolver importHook = nullptr);
};

} // namespace vm
