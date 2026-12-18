#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace vm {

enum class ErrorCode {
    Unknown = 0,

    // Loader / Lexical / Syntax (E1xxx)
    FileOpenError = 1001,
    UnknownInstruction = 1002,
    InvalidDirective = 1003,
    InvalidNumber = 1004,
    InvalidOperand = 1005,
    InvalidLabel = 1006,
    DuplicateSymbol = 1007,
    DuplicateEntry = 1008,

    // Assembler / Static Validation (E2xxx)
    InvalidOperandCount = 2001,
    InvalidOperandType = 2002,
    RegisterOutOfRange = 2003,
    UnknownLabelOrSymbol = 2004,
    EmptyProgram = 2005,
    InvalidFrameSize = 2006,
    UndefinedWord = 2007,
    CfgCallDepthError = 2008,
    CfgFrameDepthError = 2009,

    // Runtime / Interpreter (E3xxx)
    PcOutOfRange = 3001,
    MemoryOutOfRange = 3002,
    DivisionByZero = 3003,
    IntegerOverflow = 3004,
    InputError = 3005,
    StackUnderflow = 3006,
    StackOverflow = 3007,
    ReturnWithoutCall = 3008,
    InstructionLimitExceeded = 3009,
    LeaveWithoutEnter = 3010,

    // Heap / Object Model / GC (E4xxx)
    OutOfMemory = 4001,
    NullReference = 4002,
    IndexOutOfBounds = 4003,
    ClassCast = 4004,
    MissingStackMap = 4005
};

struct ErrorInfo {
    ErrorCode code = ErrorCode::Unknown;
    std::string message;
    std::string file;
    std::size_t line = 0;
    std::size_t column = 0;
    std::optional<std::int64_t> pc;
    std::string function;
    std::vector<std::string> callStack;
};

[[nodiscard]] std::string errorCodeString(ErrorCode code);
[[nodiscard]] std::string formatErrorInfo(const ErrorInfo& info);

class VmError : public std::runtime_error {
public:
    explicit VmError(ErrorInfo info);
    VmError(ErrorCode code, std::string message, std::size_t line = 0, std::size_t column = 0);

    [[nodiscard]] const ErrorInfo& info() const noexcept { return info_; }
    [[nodiscard]] ErrorCode code() const noexcept { return info_.code; }

private:
    ErrorInfo info_;
};

} // namespace vm
