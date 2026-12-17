#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vm {

class Stack {
public:
    static constexpr std::size_t kMaxDepth = 65536;

    void push(std::int64_t value);
    std::int64_t pop();
    std::int64_t top() const;
    void clear() noexcept;
    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] const std::vector<std::int64_t>& values() const noexcept { return values_; }
private:
    std::vector<std::int64_t> values_;
};

}
