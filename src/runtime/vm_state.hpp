#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace vm {

inline constexpr std::size_t kRegisterCount = 16;
inline constexpr std::size_t kMemorySize = 4096;

struct VmState {
    std::array<std::int64_t, kRegisterCount> registers{};
    std::array<std::int64_t, kMemorySize> memory{};
    std::int64_t pc = 0;
    bool zero = false;
    bool negative = false;
    bool halted = false;
    std::unordered_map<std::string, std::int64_t> symbols;

    std::int64_t& r(std::size_t index);
    const std::int64_t& r(std::size_t index) const;
};

}
