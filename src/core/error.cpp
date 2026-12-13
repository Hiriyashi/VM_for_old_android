#include "core/error.hpp"

#include <sstream>
#include <utility>

namespace vm {

std::string errorCodeString(ErrorCode code) {
    const auto numeric = static_cast<int>(code);
    if (numeric <= 0) {
        return "E0000";
    }
    return "E" + std::to_string(numeric);
}

std::string formatErrorInfo(const ErrorInfo& info) {
    std::ostringstream out;
    out << '[' << errorCodeString(info.code) << "] " << info.message;

    bool hasContext = !info.file.empty() || info.line > 0 || info.column > 0 ||
                      info.pc.has_value() || !info.function.empty() || !info.callStack.empty();
    if (!hasContext) {
        return out.str();
    }

    out << " (";
    bool first = true;
    auto sep = [&]() {
        if (!first) out << ", ";
        first = false;
    };

    if (!info.file.empty()) {
        sep();
        out << "file=" << info.file;
    }
    if (info.pc.has_value()) {
        sep();
        out << "pc=" << *info.pc;
    }
    if (info.line > 0) {
        sep();
        out << "line=" << info.line;
    }
    if (info.column > 0) {
        sep();
        out << "col=" << info.column;
    }
    if (!info.function.empty()) {
        sep();
        out << "func=" << info.function;
    }
    if (!info.callStack.empty()) {
        sep();
        out << "call_stack=[";
        for (std::size_t i = 0; i < info.callStack.size(); ++i) {
            if (i > 0) out << " -> ";
            out << info.callStack[i];
        }
        out << ']';
    }
    out << ')';
    return out.str();
}

VmError::VmError(ErrorInfo info)
    : std::runtime_error(formatErrorInfo(info)), info_(std::move(info)) {}

VmError::VmError(ErrorCode code, std::string message, std::size_t line, std::size_t column)
    : VmError(ErrorInfo{code, std::move(message), {}, line, column, std::nullopt, {}, {}}) {}

} // namespace vm
