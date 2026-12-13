#pragma once

#include "core/trace_sink.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace vm {

struct TraceEntry {
    std::int64_t pc = 0;
    std::size_t line = 0;
    Opcode opcode = Opcode::Nop;
    std::string formattedInstruction;
    std::array<std::int64_t, kRegisterCount> registers{};
    std::uint16_t touchedMask = 0;
    bool zero = false;
    bool negative = false;
};

class Tracer : public ITraceSink {
public:
    static constexpr std::size_t kDefaultCapacity = 256;

    explicit Tracer(std::ostream& output = std::cerr, std::size_t capacity = kDefaultCapacity);

    void trace(std::int64_t pc, const Instruction& instruction, const VmState& state) override;
    void onHalt() override;
    void onError(const std::string& errorMessage) override;

    [[nodiscard]] std::vector<TraceEntry> entries() const;
    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }
    [[nodiscard]] std::size_t size() const noexcept { return count_; }
    void clear() noexcept;
    void dump(std::ostream& out) const;

private:
    std::ostream& output_;
    std::size_t capacity_;
    std::vector<TraceEntry> buffer_;
    std::size_t head_ = 0;
    std::size_t count_ = 0;
};

} // namespace vm
