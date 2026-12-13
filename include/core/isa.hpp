#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace vm {

enum class Opcode {
    Nop, Halt,
    Mov, Add, Sub, Mul, Div, Mod,
    And, Or, Xor, Not,
    Cmp, Jump, JumpIfZero, JumpIfNotZero,
    JumpIfLess, JumpIfLessOrEqual, JumpIfGreater, JumpIfGreaterOrEqual,
    Load, Store,
    Input, Print,
    Push, Pop,
    Call, CallIndirect, Ret,
    Enter, Leave,
    New, NewArr, GetF, PutF, AGet, ASet, Len, InstanceOf, CheckCast, Gc
};

struct Operand {
    enum class Type { Register, Immediate, Label, Symbol, Memory };
    Type type = Type::Immediate;
    std::int64_t value = 0;
    std::string text;
    std::size_t column = 0;
};

struct Instruction {
    Opcode opcode = Opcode::Nop;
    std::vector<Operand> operands;
    std::size_t line = 0;
    std::size_t column = 0;
};

std::string opcodeName(Opcode opcode);
Opcode opcodeFromName(const std::string& name);

}
