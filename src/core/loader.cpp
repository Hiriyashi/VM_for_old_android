#include "core/loader.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace vm {

namespace {

std::string trim(std::string text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) text.erase(text.begin());
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.pop_back();
    return text;
}

std::int64_t parseInteger(const std::string& text) {
    std::size_t signLength = (!text.empty() && (text[0] == '-' || text[0] == '+')) ? 1 : 0;
    if (text.compare(signLength, 2, "0o") == 0 || text.compare(signLength, 2, "0O") == 0 ||
        text.compare(signLength, 2, "0b") == 0 || text.compare(signLength, 2, "0B") == 0) {
        const int base = (text[signLength + 1] == 'o' || text[signLength + 1] == 'O') ? 8 : 2;
        std::string digits = text.substr(0, signLength) + text.substr(signLength + 2);
        std::size_t parsed = 0;
        std::int64_t value = std::stoll(digits, &parsed, base);
        if (parsed != digits.size()) throw std::invalid_argument("invalid integer");
        return value;
    }
    std::size_t parsed = 0;
    std::int64_t value = std::stoll(text, &parsed, 0);
    if (parsed != text.size()) throw std::invalid_argument("invalid integer");
    return value;
}

std::vector<std::string> splitOperands(const std::string& text) {
    std::vector<std::string> result;
    std::string current;
    for (char c : text) {
        if (c == ',' || std::isspace(static_cast<unsigned char>(c))) {
            if (!current.empty()) {
                result.push_back(current);
                current.clear();
            }
        } else {
            current.push_back(c);
        }
    }
    if (!current.empty()) result.push_back(current);
    return result;
}

Operand parseOperand(const std::string& raw) {
    std::string text = trim(raw);
    Operand operand;
    if (text.size() >= 2 && text.front() == '[' && text.back() == ']') {
        operand.type = Operand::Type::Memory;
        text = text.substr(1, text.size() - 2);
        if (!text.empty() && (text[0] == 'r' || text[0] == 'R')) {
            operand.text = text;
        } else {
            try {
                operand.value = parseInteger(text);
            } catch (...) {
                operand.text = text;
            }
        }
        return operand;
    }
    if (!text.empty() && (text[0] == 'r' || text[0] == 'R')) {
        operand.type = Operand::Type::Register;
        std::string index = text.substr(1);
        std::size_t parsed = 0;
        operand.value = std::stoll(index, &parsed);
        if (parsed != index.size()) throw std::invalid_argument("invalid register operand: " + text);
        return operand;
    }
    try {
        operand.value = parseInteger(text);
        operand.type = Operand::Type::Immediate;
        return operand;
    } catch (...) {
        operand.type = Operand::Type::Label;
        operand.text = text;
        return operand;
    }
}

}

Program Loader::loadFromFile(const std::string& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("cannot open program file: " + path);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return parseText(buffer.str());
}

Program Loader::parseText(const std::string& text) {
    Program program;
    std::istringstream lines(text);
    std::string line;
    std::size_t lineNumber = 0;
    std::size_t instructionIndex = 0;

    while (std::getline(lines, line)) {
        ++lineNumber;
        if (auto pos = line.find('#'); pos != std::string::npos) line.erase(pos);
        if (auto pos = line.find(';'); pos != std::string::npos) line.erase(pos);
        line = trim(line);
        if (line.empty()) continue;

        if (!line.empty() && line.front() == '.') {
            std::istringstream directive(line);
            std::string name;
            directive >> name;
            std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            if (name == ".data") continue;
            if (name == ".text") continue;
            if (name == ".word" || name == ".constant") {
                std::string symbol;
                std::string valueText;
                directive >> symbol >> valueText;
                if (symbol.empty()) throw std::runtime_error("missing symbol at line " + std::to_string(lineNumber));
                if (symbol.back() == ':') symbol.pop_back();
                std::string extra;
                if (valueText.empty() || (directive >> extra)) {
                    throw std::runtime_error("invalid constant declaration at line " +
                                             std::to_string(lineNumber));
                }
                std::int64_t value;
                try {
                    value = parseInteger(valueText);
                } catch (const std::exception&) {
                    throw std::runtime_error("invalid constant value at line " +
                                             std::to_string(lineNumber));
                }
                if (!program.symbols.emplace(symbol, value).second) {
                    throw std::runtime_error("duplicate symbol '" + symbol + "' at line " +
                                             std::to_string(lineNumber));
                }
            } else if (name == ".entry") {
                std::string label;
                std::string extra;
                if (!(directive >> label) || (directive >> extra)) {
                    throw std::runtime_error("invalid entry declaration at line " +
                                             std::to_string(lineNumber));
                }
                program.entryLabel = label;
            } else {
                throw std::runtime_error("unknown directive '" + name + "' at line " + std::to_string(lineNumber));
            }
            continue;
        }

        auto colon = line.find(':');
        if (colon != std::string::npos) {
            std::string label = trim(line.substr(0, colon));
            if (label.empty()) throw std::runtime_error("empty label at line " + std::to_string(lineNumber));
            if (program.labels.count(label)) {
                throw std::runtime_error("duplicate label '" + label + "' at line " + std::to_string(lineNumber));
            }
            program.labels[label] = instructionIndex;
            line = trim(line.substr(colon + 1));
            if (line.empty()) continue;
        }

        std::istringstream words(line);
        std::string opcodeText;
        words >> opcodeText;
        std::string remainder;
        std::getline(words, remainder);

        Instruction instruction;
        instruction.line = lineNumber;
        instruction.opcode = opcodeFromName(opcodeText);
        for (const auto& operandText : splitOperands(remainder)) {
            instruction.operands.push_back(parseOperand(operandText));
        }
        program.instructions.push_back(std::move(instruction));
        ++instructionIndex;
    }
    return program;
}

}
