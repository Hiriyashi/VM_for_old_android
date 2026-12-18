#pragma once

#include "core/loader.hpp"
#include "core/profile_hook.hpp"

#include <chrono>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace vm {

struct FunctionProfile {
    std::string label;
    std::uint64_t callCount = 0;
    std::uint64_t selfSteps = 0;
    std::uint64_t inclusiveSteps = 0;
    std::uint64_t sampleHits = 0;
    std::uint64_t selfNs = 0;
    std::uint64_t inclusiveNs = 0;
};

class Profiler : public IProfileHook {
public:
    enum class Mode { Sampling, Instrumentation };

    explicit Profiler(const Program& program, Mode mode = Mode::Sampling,
                      std::uint64_t sampleIntervalMs = 1, bool deterministic = false);

    void setDeterministic(bool enabled) noexcept { deterministic_ = enabled; }
    void setLoadTimeNs(std::uint64_t ns) noexcept { loadTimeNs_ = ns; }
    void setVerifyTimeNs(std::uint64_t ns) noexcept { verifyTimeNs_ = ns; }

    void onStart(const std::string& entryLabel) override;
    void onCall(std::size_t targetPc, const std::string& label) override;
    void onReturn() override;
    void onStep(std::size_t pc) override;
    void onGcPause(std::uint64_t ns) override { gcPauseNs_ += ns; }
    void onHalt() override;

    [[nodiscard]] std::vector<FunctionProfile> results() const;
    [[nodiscard]] std::string hotLabel() const;
    [[nodiscard]] std::string formatSummary() const;
    [[nodiscard]] std::string formatJson() const;

private:
    struct ActiveFrame {
        std::string label;
        std::chrono::steady_clock::time_point enterTime;
        std::uint64_t childTimeNs = 0;
    };

    const Program& program_;
    Mode mode_;
    std::uint64_t sampleIntervalNs_;
    bool deterministic_ = false;
    std::uint64_t loadTimeNs_ = 0;
    std::uint64_t verifyTimeNs_ = 0;
    std::uint64_t allocCount_ = 0;
    std::uint64_t gcPauseNs_ = 0;

    std::unordered_map<std::string, FunctionProfile> stats_;
    std::vector<ActiveFrame> stack_;
    std::chrono::steady_clock::time_point lastSampleTime_;

    std::string labelForPc(std::size_t pc) const;
};

} // namespace vm
