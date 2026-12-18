#include "core/isa.hpp"
#include "core/error.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_map>

namespace vm {

Opcode opcodeFromName(const std::string& input) {
    std::string name = input;
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });

    static const std::unordered_map<std::string, Opcode> opcodes{
        {"NOP", Opcode::Nop}, {"HALT", Opcode::Halt}, {"MOV", Opcode::Mov},
        {"ADD", Opcode::Add}, {"SUB", Opcode::Sub}, {"MUL", Opcode::Mul},
        {"DIV", Opcode::Div}, {"MOD", Opcode::Mod}, {"AND", Opcode::And},
        {"OR", Opcode::Or}, {"XOR", Opcode::Xor}, {"NOT", Opcode::Not},
        {"CMP", Opcode::Cmp}, {"JMP", Opcode::Jump}, {"JZ", Opcode::JumpIfZero},
        {"JE", Opcode::JumpIfZero}, {"JNZ", Opcode::JumpIfNotZero}, {"JNE", Opcode::JumpIfNotZero},
        {"JL", Opcode::JumpIfLess}, {"JLE", Opcode::JumpIfLessOrEqual},
        {"JG", Opcode::JumpIfGreater}, {"JGE", Opcode::JumpIfGreaterOrEqual},
        {"LOAD", Opcode::Load}, {"STORE", Opcode::Store}, {"INPUT", Opcode::Input},
        {"PRINT", Opcode::Print}, {"PUSH", Opcode::Push}, {"POP", Opcode::Pop},
        {"CALL", Opcode::Call}, {"CALLI", Opcode::CallIndirect}, {"RET", Opcode::Ret},
        {"ENTER", Opcode::Enter}, {"LEAVE", Opcode::Leave},
        {"NEW", Opcode::New}, {"NEWARR", Opcode::NewArr},
        {"GETF", Opcode::GetF}, {"PUTF", Opcode::PutF},
        {"AGET", Opcode::AGet}, {"ASET", Opcode::ASet},
        {"LEN", Opcode::Len}, {"INSTANCEOF", Opcode::InstanceOf},
        {"CHECKCAST", Opcode::CheckCast}, {"GC", Opcode::Gc}
    };
    auto it = opcodes.find(name);
    if (it == opcodes.end()) {
        throw VmError(ErrorCode::UnknownInstruction, "unknown instruction: " + input);
    }
    return it->second;
}

std::string opcodeName(Opcode opcode) {
    switch (opcode) {
        case Opcode::Nop: return "NOP";
        case Opcode::Halt: return "HALT";
        case Opcode::Mov: return "MOV";
        case Opcode::Add: return "ADD";
        case Opcode::Sub: return "SUB";
        case Opcode::Mul: return "MUL";
        case Opcode::Div: return "DIV";
        case Opcode::Mod: return "MOD";
        case Opcode::And: return "AND";
        case Opcode::Or: return "OR";
        case Opcode::Xor: return "XOR";
        case Opcode::Not: return "NOT";
        case Opcode::Cmp: return "CMP";
        case Opcode::Jump: return "JMP";
        case Opcode::JumpIfZero: return "JZ";
        case Opcode::JumpIfNotZero: return "JNZ";
        case Opcode::JumpIfLess: return "JL";
        case Opcode::JumpIfLessOrEqual: return "JLE";
        case Opcode::JumpIfGreater: return "JG";
        case Opcode::JumpIfGreaterOrEqual: return "JGE";
        case Opcode::Load: return "LOAD";
        case Opcode::Store: return "STORE";
        case Opcode::Input: return "INPUT";
        case Opcode::Print: return "PRINT";
        case Opcode::Push: return "PUSH";
        case Opcode::Pop: return "POP";
        case Opcode::Call: return "CALL";
        case Opcode::CallIndirect: return "CALLI";
        case Opcode::Ret: return "RET";
        case Opcode::Enter: return "ENTER";
        case Opcode::Leave: return "LEAVE";
        case Opcode::New: return "NEW";
        case Opcode::NewArr: return "NEWARR";
        case Opcode::GetF: return "GETF";
        case Opcode::PutF: return "PUTF";
        case Opcode::AGet: return "AGET";
        case Opcode::ASet: return "ASET";
        case Opcode::Len: return "LEN";
        case Opcode::InstanceOf: return "INSTANCEOF";
        case Opcode::CheckCast: return "CHECKCAST";
        case Opcode::Gc: return "GC";
    }
    return "UNKNOWN";
}

}
