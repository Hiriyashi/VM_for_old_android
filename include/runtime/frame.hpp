#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace vm {

struct Frame {
    static constexpr std::size_t kNoCaller = std::numeric_limits<std::size_t>::max();

    std::int64_t pc = 0;
    std::string functionLabel;
    std::size_t callerFrameIndex = kNoCaller;
    std::size_t localBase = 0;
    std::size_t localCount = 0;
    std::uint32_t stackMapId = 0;       // reserved for Stage 4 GC
    std::uint32_t exceptionHandler = 0; // reserved for later
    std::uint32_t taskId = 0;           // reserved for later
};

class FrameStack {
public:
    static constexpr std::size_t kMaxFrames = 4096;
    static constexpr std::size_t kMaxLocals = 65536;

    void enter(std::int64_t pc, std::string functionLabel, std::size_t localCount);
    void leave();
    void clear() noexcept;

    [[nodiscard]] bool empty() const noexcept { return frames_.empty(); }
    [[nodiscard]] std::size_t depth() const noexcept { return frames_.size(); }
    [[nodiscard]] const Frame& current() const;
    [[nodiscard]] const std::vector<Frame>& frames() const noexcept { return frames_; }

    [[nodiscard]] std::int64_t getLocal(std::size_t index) const;
    void setLocal(std::size_t index, std::int64_t value);
    [[nodiscard]] const std::vector<std::int64_t>& localValues() const noexcept { return locals_; }

private:
    std::vector<Frame> frames_;
    std::vector<std::int64_t> locals_;
};

} // namespace vm
