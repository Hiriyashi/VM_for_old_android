#pragma once

#include "core/trace_sink.hpp"

#include <iostream>
#include <cstddef>

namespace vm {

class Tracer : public ITraceSink {
public:
    explicit Tracer(std::ostream& output = std::cerr);
    void trace(std::int64_t pc, const Instruction& instruction, const VmState& state) override;
private:
    std::ostream& output_;
};

}
