#include "runtime/stack.hpp"
#include "core/error.hpp"

namespace vm {

void Stack::push(std::int64_t value) {
    if (values_.size() >= kMaxDepth) {
        throw VmError(ErrorCode::StackOverflow, "data stack overflow");
    }
    values_.push_back(value);
}

std::int64_t Stack::pop() {
    if (empty()) {
        throw VmError(ErrorCode::StackUnderflow, "stack underflow");
    }
    auto value = values_.back();
    values_.pop_back();
    return value;
}

std::int64_t Stack::top() const {
    if (empty()) {
        throw VmError(ErrorCode::StackUnderflow, "stack is empty");
    }
    return values_.back();
}

void Stack::clear() noexcept {
    values_.clear();
}

bool Stack::empty() const noexcept {
    return values_.empty();
}

std::size_t Stack::size() const noexcept {
    return values_.size();
}

}
