#include "runtime/frame.hpp"
#include "core/error.hpp"

#include <utility>

namespace vm {

void FrameStack::enter(std::int64_t pc, std::string functionLabel, std::size_t localCount) {
    if (frames_.size() >= kMaxFrames) {
        throw VmError(ErrorCode::StackOverflow, "frame stack overflow");
    }
    if (locals_.size() + localCount > kMaxLocals) {
        throw VmError(ErrorCode::StackOverflow, "frame local storage overflow");
    }

    const std::size_t callerIdx = frames_.empty() ? Frame::kNoCaller : frames_.size() - 1;
    const std::size_t base = locals_.size();
    locals_.resize(base + localCount, 0);

    Frame frame;
    frame.pc = pc;
    frame.functionLabel = std::move(functionLabel);
    frame.callerFrameIndex = callerIdx;
    frame.localBase = base;
    frame.localCount = localCount;
    frames_.push_back(std::move(frame));
}

void FrameStack::leave() {
    if (frames_.empty()) {
        throw VmError(ErrorCode::LeaveWithoutEnter, "LEAVE without matching ENTER");
    }
    const Frame& top = frames_.back();
    locals_.resize(top.localBase);
    frames_.pop_back();
}

void FrameStack::clear() noexcept {
    frames_.clear();
    locals_.clear();
}

const Frame& FrameStack::current() const {
    if (frames_.empty()) {
        throw VmError(ErrorCode::LeaveWithoutEnter, "no active frame");
    }
    return frames_.back();
}

std::int64_t FrameStack::getLocal(std::size_t index) const {
    const Frame& top = current();
    if (index >= top.localCount) {
        throw VmError(ErrorCode::InvalidFrameSize, "local index out of range");
    }
    return locals_[top.localBase + index];
}

void FrameStack::setLocal(std::size_t index, std::int64_t value) {
    const Frame& top = current();
    if (index >= top.localCount) {
        throw VmError(ErrorCode::InvalidFrameSize, "local index out of range");
    }
    locals_[top.localBase + index] = value;
}

} // namespace vm
