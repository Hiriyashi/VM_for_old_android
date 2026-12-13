#pragma once

#include <cstddef>
#include <string>

namespace vm {

class IProfileHook {
public:
    virtual ~IProfileHook() = default;
    virtual void onStart(const std::string& entryLabel) = 0;
    virtual void onCall(std::size_t targetPc, const std::string& label) = 0;
    virtual void onReturn() = 0;
    virtual void onStep(std::size_t pc) = 0;
    virtual void onGcPause(std::uint64_t ns) { (void)ns; }
    virtual void onHalt() = 0;
};

} // namespace vm
