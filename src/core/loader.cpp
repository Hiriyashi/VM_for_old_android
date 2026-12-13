#include "core/loader.hpp"
#include "core/error.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <utility>

namespace vm {

namespace {

std::string trim(std::string text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) text.erase(text.begin());
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.pop_back();
    return text;
}

bool isRegisterToken(const std::string& text) {
    if (text.size() < 2 || (text[0] != 'r' && text[0] != 'R')) {
        return false;
    }
    return std::all_of(text.begin() + 1, text.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
}

bool isValidIdentifier(const std::string& text) {
    if (text.empty()) return false;
    const unsigned char first = static_cast<unsigned char>(text[0]);
    if (!std::isalpha(first) && first != '_') return false;
    for (std::size_t i = 1; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (!std::isalnum(c) && c != '_' && c != '.') return false;
    }
    return true;
}

bool looksNumeric(const std::string& text) {
    if (text.empty()) return false;
    const unsigned char first = static_cast<unsigned char>(text[0]);
    return std::isdigit(first) != 0 || first == '+' || first == '-';
}

std::int64_t parseInteger(const std::string& text, const std::string& file,
                          std::size_t line, std::size_t col) {
    try {
        std::size_t signLength = (!text.empty() && (text[0] == '-' || text[0] == '+')) ? 1 : 0;
        if (text.size() >= signLength + 2 &&
            (text.compare(signLength, 2, "0o") == 0 || text.compare(signLength, 2, "0O") == 0 ||
             text.compare(signLength, 2, "0b") == 0 || text.compare(signLength, 2, "0B") == 0)) {
            const int base = (text[signLength + 1] == 'o' || text[signLength + 1] == 'O') ? 8 : 2;
            std::string digits = text.substr(0, signLength) + text.substr(signLength + 2);
            if (digits.empty() || (signLength == 1 && digits.size() == 1)) {
                throw VmError(ErrorInfo{ErrorCode::InvalidNumber, "invalid integer literal: " + text,
                                        file, line, col, std::nullopt, {}, {}});
            }
            std::size_t parsed = 0;
            std::int64_t value = std::stoll(digits, &parsed, base);
            if (parsed != digits.size()) {
                throw VmError(ErrorInfo{ErrorCode::InvalidNumber, "invalid integer literal: " + text,
                                        file, line, col, std::nullopt, {}, {}});
            }
            return value;
        }
        std::size_t parsed = 0;
        std::int64_t value = std::stoll(text, &parsed, 0);
        if (parsed != text.size()) {
            throw VmError(ErrorInfo{ErrorCode::InvalidNumber, "invalid integer literal: " + text,
                                    file, line, col, std::nullopt, {}, {}});
        }
        return value;
    } catch (const VmError&) {
        throw;
    } catch (const std::out_of_range&) {
        throw VmError(ErrorInfo{ErrorCode::InvalidNumber, "integer literal out of 64-bit range: " + text,
                                file, line, col, std::nullopt, {}, {}});
    } catch (const std::exception&) {
        throw VmError(ErrorInfo{ErrorCode::InvalidNumber, "invalid integer literal: " + text,
                                file, line, col, std::nullopt, {}, {}});
    }
}

struct TokenSlice {
    std::string text;
    std::size_t column = 0;
};

std::vector<TokenSlice> splitOperands(const std::string& text, std::size_t baseColumn,
                                      const std::string& file, std::size_t line) {
    std::vector<TokenSlice> result;
    std::string current;
    std::size_t currentCol = 0;
    bool inBrackets = false;
    bool expectOperandAfterComma = false;

    auto flushCurrent = [&]() {
        if (!current.empty()) {
            result.push_back({current, currentCol});
            current.clear();
            expectOperandAfterComma = false;
        }
    };

    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        const std::size_t col = baseColumn + i;
        if (inBrackets) {
            if (c == '[') {
                throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "nested '[' in memory operand",
                                        file, line, col, std::nullopt, {}, {}});
            }
            current.push_back(c);
            if (c == ']') {
                inBrackets = false;
                flushCurrent();
            }
            continue;
        }

        if (c == '[') {
            if (!current.empty()) {
                throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "unexpected '[' in operand",
                                        file, line, col, std::nullopt, {}, {}});
            }
            inBrackets = true;
            currentCol = col;
            current.push_back(c);
        } else if (c == ']') {
            throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "unexpected ']' in operand",
                                    file, line, col, std::nullopt, {}, {}});
        } else if (c == ',') {
            if (current.empty() && (result.empty() || expectOperandAfterComma)) {
                throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "empty operand before ','",
                                        file, line, col, std::nullopt, {}, {}});
            }
            flushCurrent();
            expectOperandAfterComma = true;
        } else if (std::isspace(static_cast<unsigned char>(c))) {
            flushCurrent();
        } else {
            if (current.empty()) currentCol = col;
            current.push_back(c);
        }
    }

    if (inBrackets) {
        throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "unclosed '[' in memory operand",
                                file, line, currentCol, std::nullopt, {}, {}});
    }
    flushCurrent();
    if (expectOperandAfterComma) {
        throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "trailing ',' in operand list",
                                file, line, baseColumn + text.size(), std::nullopt, {}, {}});
    }
    return result;
}

std::int64_t parseRegisterIndex(const std::string& text, const std::string& file,
                                std::size_t line, std::size_t col) {
    try {
        std::size_t parsed = 0;
        std::int64_t value = std::stoll(text.substr(1), &parsed, 10);
        if (parsed != text.size() - 1) {
            throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "invalid register operand: " + text,
                                    file, line, col, std::nullopt, {}, {}});
        }
        return value;
    } catch (const VmError&) {
        throw;
    } catch (const std::out_of_range&) {
        throw VmError(ErrorInfo{ErrorCode::RegisterOutOfRange, "register index out of range: " + text,
                                file, line, col, std::nullopt, {}, {}});
    } catch (const std::exception&) {
        throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "invalid register operand: " + text,
                                file, line, col, std::nullopt, {}, {}});
    }
}

Operand parseOperand(const TokenSlice& slice, const std::string& file, std::size_t line) {
    std::string text = trim(slice.text);
    Operand operand;
    operand.column = slice.column;

    if (text.size() >= 2 && text.front() == '[' && text.back() == ']') {
        operand.type = Operand::Type::Memory;
        std::string inner = trim(text.substr(1, text.size() - 2));
        if (inner.empty()) {
            throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "empty memory operand '[]'",
                                    file, line, slice.column, std::nullopt, {}, {}});
        }
        if (isRegisterToken(inner)) {
            (void)parseRegisterIndex(inner, file, line, slice.column);
            operand.text = inner;
        } else if (looksNumeric(inner)) {
            operand.value = parseInteger(inner, file, line, slice.column);
        } else if (isValidIdentifier(inner)) {
            operand.text = inner;
        } else {
            throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "invalid memory operand: [" + inner + "]",
                                    file, line, slice.column, std::nullopt, {}, {}});
        }
        return operand;
    }

    if (isRegisterToken(text)) {
        operand.type = Operand::Type::Register;
        operand.value = parseRegisterIndex(text, file, line, slice.column);
        return operand;
    }

    if (looksNumeric(text)) {
        operand.type = Operand::Type::Immediate;
        operand.value = parseInteger(text, file, line, slice.column);
        return operand;
    }

    if (isValidIdentifier(text)) {
        operand.type = Operand::Type::Label;
        operand.text = text;
        return operand;
    }

    throw VmError(ErrorInfo{ErrorCode::InvalidOperand, "invalid operand: " + text,
                            file, line, slice.column, std::nullopt, {}, {}});
}

} // namespace

Program Loader::loadFromFile(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw VmError(ErrorInfo{ErrorCode::FileOpenError, "cannot open program file: " + path,
                                path, 0, 0, std::nullopt, {}, {}});
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return parseText(buffer.str(), path);
}

Program Loader::parseText(const std::string& text, const std::string& sourceFile) {
    Program program;
    program.sourceFile = sourceFile;
    std::istringstream lines(text);
    std::string rawLine;
    std::size_t lineNumber = 0;
    std::size_t instructionIndex = 0;
    bool hasEntry = false;
    bool inFunc = false;
    bool inClass = false;

    while (std::getline(lines, rawLine)) {
        ++lineNumber;
        std::string line = rawLine;
        if (auto pos = line.find('#'); pos != std::string::npos) line.erase(pos);
        if (auto pos = line.find(';'); pos != std::string::npos) line.erase(pos);

        std::size_t leadingSpaces = 0;
        while (leadingSpaces < line.size() &&
               std::isspace(static_cast<unsigned char>(line[leadingSpaces]))) {
            ++leadingSpaces;
        }
        line = trim(line);
        if (line.empty()) continue;

        std::size_t currentCol = leadingSpaces + 1;

        if (line.front() == '.') {
            std::istringstream directive(line);
            std::string name;
            directive >> name;
            std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            if (name == ".data" || name == ".text") {
                std::string extra;
                if (directive >> extra) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective,
                                            "unexpected tokens after " + name,
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                continue;
            }
            if (name == ".word" || name == ".constant") {
                std::string symbol;
                std::string valueText;
                directive >> symbol >> valueText;
                if (symbol.empty()) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "missing symbol name",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                if (symbol.back() == ':') symbol.pop_back();
                if (!isValidIdentifier(symbol) || isRegisterToken(symbol)) {
                    throw VmError(ErrorInfo{ErrorCode::DuplicateSymbol,
                                            "invalid or reserved constant name '" + symbol + "'",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                std::string extra;
                if (valueText.empty() || (directive >> extra)) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "invalid constant declaration",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                std::int64_t val = parseInteger(valueText, sourceFile, lineNumber, currentCol);
                if (!program.symbols.emplace(symbol, val).second) {
                    throw VmError(ErrorInfo{ErrorCode::DuplicateSymbol,
                                            "duplicate symbol '" + symbol + "'",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                program.symbolLines[symbol] = lineNumber;
            } else if (name == ".entry") {
                if (hasEntry) {
                    throw VmError(ErrorInfo{ErrorCode::DuplicateEntry,
                                            "duplicate .entry directive",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                std::string label;
                std::string extra;
                if (!(directive >> label) || (directive >> extra)) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "invalid .entry declaration",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                if (!isValidIdentifier(label)) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidLabel,
                                            "invalid entry label name '" + label + "'",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                program.entryLabel = label;
                hasEntry = true;
            } else if (name == ".func") {
                if (inFunc) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective,
                                            "nested .func without .endfunc",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                std::string funcName;
                std::string extra;
                if (!(directive >> funcName) || (directive >> extra)) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "invalid .func declaration",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                if (!isValidIdentifier(funcName) || isRegisterToken(funcName)) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidLabel,
                                            "invalid function name '" + funcName + "'",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                if (program.labels.count(funcName)) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidLabel,
                                            "duplicate label '" + funcName + "'",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                program.labels[funcName] = instructionIndex;
                program.functions.push_back(FunctionMeta{funcName, instructionIndex, instructionIndex, 0, false});
                inFunc = true;
            } else if (name == ".endfunc") {
                std::string extra;
                if (directive >> extra) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective,
                                            "unexpected tokens after .endfunc",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                if (!inFunc || program.functions.empty()) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective,
                                            ".endfunc without matching .func",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                program.functions.back().endPc = instructionIndex;
                program.functions.back().closed = true;
                inFunc = false;
            } else if (name == ".local") {
                std::string countText;
                std::string extra;
                if (!(directive >> countText) || (directive >> extra)) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "invalid .local declaration",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                if (!inFunc || program.functions.empty()) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective,
                                            ".local must appear inside .func/.endfunc",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                std::int64_t count = parseInteger(countText, sourceFile, lineNumber, currentCol);
                if (count < 0) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidFrameSize,
                                            ".local count must be non-negative",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                program.functions.back().localCount = static_cast<std::size_t>(count);
            } else if (name == ".class") {
                if (inClass) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "nested .class without .endclass",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                std::string clsName, kw, parentName;
                directive >> clsName;
                if (clsName.empty() || !isValidIdentifier(clsName)) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "invalid .class declaration",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                ClassMeta meta;
                meta.id = static_cast<std::uint32_t>(program.classes.size());
                meta.name = clsName;
                if (directive >> kw) {
                    if (kw == "extends" && (directive >> parentName)) {
                        for (const auto& c : program.classes) {
                            if (c.name == parentName) {
                                meta.parentId = static_cast<std::int32_t>(c.id);
                                break;
                            }
                        }
                    } else {
                        throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "invalid .class extends clause",
                                                sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                    }
                }
                program.classes.push_back(std::move(meta));
                inClass = true;
            } else if (name == ".field") {
                if (!inClass || program.classes.empty()) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, ".field outside .class",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                std::string fname, ftype;
                if (!(directive >> fname)) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "invalid .field declaration",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                bool isRef = (directive >> ftype) && ftype == "ref";
                FieldMeta fm{fname, program.classes.back().fields.size(), isRef};
                program.classes.back().fields.push_back(std::move(fm));
            } else if (name == ".method") {
                if (!inClass || program.classes.empty()) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, ".method outside .class",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                std::string mname, mlabel;
                if (!(directive >> mname >> mlabel)) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "invalid .method declaration",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                program.classes.back().methods[mname] = mlabel;
            } else if (name == ".endclass") {
                if (!inClass) {
                    throw VmError(ErrorInfo{ErrorCode::InvalidDirective, ".endclass without .class",
                                            sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
                }
                inClass = false;
            } else {
                throw VmError(ErrorInfo{ErrorCode::InvalidDirective, "unknown directive '" + name + "'",
                                        sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
            }
            continue;
        }

        auto colon = line.find(':');
        if (colon != std::string::npos) {
            std::string label = trim(line.substr(0, colon));
            if (label.empty() || !isValidIdentifier(label) || isRegisterToken(label)) {
                throw VmError(ErrorInfo{ErrorCode::InvalidLabel,
                                        "invalid label name '" + label + "'",
                                        sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
            }
            if (program.labels.count(label)) {
                throw VmError(ErrorInfo{ErrorCode::InvalidLabel,
                                        "duplicate label '" + label + "'",
                                        sourceFile, lineNumber, currentCol, std::nullopt, {}, {}});
            }
            program.labels[label] = instructionIndex;
            std::string afterColon = line.substr(colon + 1);
            std::size_t afterTrim = 0;
            while (afterTrim < afterColon.size() &&
                   std::isspace(static_cast<unsigned char>(afterColon[afterTrim]))) {
                ++afterTrim;
            }
            currentCol += colon + 1 + afterTrim;
            line = trim(afterColon);
            if (line.empty()) continue;
        }

        std::size_t opcodeEnd = 0;
        while (opcodeEnd < line.size() && !std::isspace(static_cast<unsigned char>(line[opcodeEnd]))) {
            ++opcodeEnd;
        }
        std::string opcodeText = line.substr(0, opcodeEnd);
        std::size_t remStart = opcodeEnd;
        while (remStart < line.size() && std::isspace(static_cast<unsigned char>(line[remStart]))) {
            ++remStart;
        }
        std::string remainder = line.substr(remStart);

        Instruction instruction;
        instruction.line = lineNumber;
        instruction.column = currentCol;
        try {
            instruction.opcode = opcodeFromName(opcodeText);
        } catch (const VmError& err) {
            ErrorInfo info = err.info();
            info.file = sourceFile;
            info.line = lineNumber;
            info.column = currentCol;
            throw VmError(std::move(info));
        }

        for (const auto& slice : splitOperands(remainder, currentCol + remStart, sourceFile, lineNumber)) {
            instruction.operands.push_back(parseOperand(slice, sourceFile, lineNumber));
        }
        program.instructions.push_back(std::move(instruction));
        ++instructionIndex;
    }

    if (!program.entryLabel.empty()) {
        auto it = program.labels.find(program.entryLabel);
        if (it != program.labels.end()) {
            program.entry = it->second;
        }
    }
    return program;
}

} // namespace vm
