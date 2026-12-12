#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vm {

class Stack {
public:
    void push(std::int64_t value);
    std::int64_t pop();
    std::int64_t top() const;
    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
private:
    std::vector<std::int64_t> values_;
};

}
