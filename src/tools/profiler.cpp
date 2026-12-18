#include "tools/profiler.hpp"

#include <algorithm>
#include <sstream>

namespace vm {

Profiler::Profiler(const Program& program, Mode mode, std::uint64_t sampleIntervalMs,
                   bool deterministic)
    : program_(program),
      mode_(mode),
      sampleIntervalNs_(sampleIntervalMs * 1'000'000ULL),
      deterministic_(deterministic),
      lastSampleTime_(std::chrono::steady_clock::now()) {}

std::string Profiler::labelForPc(std::size_t pc) const {
    std::string best = "<entry>";
    std::size_t bestAddr = 0;
    bool found = false;
    for (const auto& [name, addr] : program_.labels) {
        if (addr <= pc && (!found || addr > bestAddr || (addr == bestAddr && name < best))) {
            best = name;
            bestAddr = addr;
            found = true;
        }
    }
    return best;
}

void Profiler::onStart(const std::string& entryLabel) {
    stats_.clear();
    stack_.clear();
    const auto now = std::chrono::steady_clock::now();
    lastSampleTime_ = now;
    stats_[entryLabel].label = entryLabel;
    stats_[entryLabel].callCount = 1;
    stack_.push_back(ActiveFrame{entryLabel, now, 0});
}

void Profiler::onCall(std::size_t targetPc, const std::string& label) {
    (void)targetPc;
    if (mode_ != Mode::Instrumentation) {
        return;
    }
    const auto now = std::chrono::steady_clock::now();
    stats_[label].label = label;
    ++stats_[label].callCount;
    stack_.push_back(ActiveFrame{label, now, 0});
}

void Profiler::onReturn() {
    if (mode_ != Mode::Instrumentation || stack_.size() <= 1) {
        return;
    }
    const auto now = std::chrono::steady_clock::now();
    const ActiveFrame top = stack_.back();
    stack_.pop_back();
    const auto elapsed = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(now - top.enterTime).count());
    stats_[top.label].inclusiveNs += elapsed;
    stats_[top.label].selfNs += elapsed >= top.childTimeNs ? elapsed - top.childTimeNs : 0;
    if (!stack_.empty()) stack_.back().childTimeNs += elapsed;
}

void Profiler::onStep(std::size_t pc) {
    if (mode_ == Mode::Instrumentation) {
        if (!stack_.empty()) {
            ++stats_[stack_.back().label].selfSteps;
            for (const auto& frame : stack_) {
                ++stats_[frame.label].inclusiveSteps;
            }
        }
        return;
    }

    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(now - lastSampleTime_).count());
    if (elapsed >= sampleIntervalNs_) {
        lastSampleTime_ = now;
        const std::string lbl = labelForPc(pc);
        stats_[lbl].label = lbl;
        ++stats_[lbl].sampleHits;
    }
}

void Profiler::onHalt() {
    const auto now = std::chrono::steady_clock::now();
    while (!stack_.empty()) {
        const ActiveFrame top = stack_.back();
        stack_.pop_back();
        const auto elapsed = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(now - top.enterTime).count());
        stats_[top.label].inclusiveNs += elapsed;
        stats_[top.label].selfNs += elapsed >= top.childTimeNs ? elapsed - top.childTimeNs : 0;
        if (!stack_.empty()) stack_.back().childTimeNs += elapsed;
    }
}

std::vector<FunctionProfile> Profiler::results() const {
    std::vector<FunctionProfile> out;
    out.reserve(stats_.size());
    for (const auto& [name, fp] : stats_) {
        (void)name;
        out.push_back(fp);
    }
    std::sort(out.begin(), out.end(), [](const FunctionProfile& a, const FunctionProfile& b) {
        const std::uint64_t scoreA = a.selfSteps + a.sampleHits;
        const std::uint64_t scoreB = b.selfSteps + b.sampleHits;
        if (scoreA != scoreB) return scoreA > scoreB;
        return a.label < b.label;
    });
    return out;
}

std::string Profiler::hotLabel() const {
    const auto res = results();
    return res.empty() ? std::string{} : res.front().label;
}

std::string Profiler::formatSummary() const {
    std::ostringstream out;
    out << "Profile (" << (mode_ == Mode::Instrumentation ? "instrument" : "sampling") << "):\n";
    out << "  load_ns=" << loadTimeNs_ << " verify_ns=" << verifyTimeNs_
        << " allocs=" << allocCount_ << " gc_pause_ns=" << gcPauseNs_ << '\n';
    for (const auto& fp : results()) {
        out << "  " << fp.label << ": calls=" << fp.callCount
            << " self_steps=" << fp.selfSteps
            << " inclusive_steps=" << fp.inclusiveSteps
            << " samples=" << fp.sampleHits
            << " self_ns=" << fp.selfNs << '\n';
    }
    return out.str();
}

std::string Profiler::formatJson() const {
    std::ostringstream out;
    out << "{\n";
    out << "  \"mode\": \"" << (mode_ == Mode::Instrumentation ? "instrument" : "sampling") << "\",\n";
    if (!deterministic_) {
        out << "  \"load_time_ns\": " << loadTimeNs_ << ",\n";
        out << "  \"verify_time_ns\": " << verifyTimeNs_ << ",\n";
        out << "  \"gc_pause_ns\": " << gcPauseNs_ << ",\n";
    }
    out << "  \"alloc_count\": " << allocCount_ << ",\n";
    out << "  \"functions\": [\n";
    const auto res = results();
    for (std::size_t i = 0; i < res.size(); ++i) {
        const auto& fp = res[i];
        out << "    {\"label\": \"" << fp.label << "\", \"calls\": " << fp.callCount
            << ", \"self_steps\": " << fp.selfSteps
            << ", \"inclusive_steps\": " << fp.inclusiveSteps
            << ", \"samples\": " << fp.sampleHits;
        if (!deterministic_) {
            out << ", \"self_ns\": " << fp.selfNs
                << ", \"inclusive_ns\": " << fp.inclusiveNs;
        }
        out << "}";
        if (i + 1 < res.size()) out << ',';
        out << '\n';
    }
    out << "  ]\n}\n";
    return out.str();
}

} // namespace vm
