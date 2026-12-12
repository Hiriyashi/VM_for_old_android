#include "runtime/stack.hpp"

#include <stdexcept>

namespace vm {

void Stack::push(std::int64_t value) {
    values_.push_back(value);
}

std::int64_t Stack::pop() {
    if (empty()) {
        throw std::underflow_error("stack underflow");
    }
    auto value = values_.back();
    values_.pop_back();
    return value;
}

std::int64_t Stack::top() const {
    if (empty()) {
        throw std::underflow_error("stack is empty");
    }
    return values_.back();
}

bool Stack::empty() const noexcept {
    return values_.empty();
}

std::size_t Stack::size() const noexcept {
    return values_.size();
}

}
