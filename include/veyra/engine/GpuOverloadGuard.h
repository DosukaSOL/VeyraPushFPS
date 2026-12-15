#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace veyra::engine {
// Veyra 079b7f62 thresholds, adapted for PushFPS's manual priority settings.
// This diagnoses sustained pressure only. It has no scheduling or settings API.
class GpuOverloadGuard {
public:
    enum class Reason { None, GpuUtil, ScanoutWait, DwmComposition };
    struct Context {
        uint64_t session, revision, adapter;
        bool fullscreen;
        int priority;
        bool operator==(const Context&) const = default;
    };
    struct Input {
        Context context;
        bool steady;
        int64_t nowMs, gpuSampleMs, displaySampleMs; // steady_clock, -1 for missing samples
        double gpuUtil, scanoutP95Ms, refreshHz;
        int compositionMode;
    };

    Reason reason() const { return reason_; }

    // True once per warning. Re-reading a snapshot cannot advance its timer.
    bool update(const Input& in) {
        if (context_ != in.context || in.nowMs < lastMs_ || in.nowMs - lastMs_ > kExpiryMs) {
            *this = {};
            context_ = in.context;
        }
        lastMs_ = in.nowMs;
        if (!in.steady) {
            gpuSince_ = scanoutSince_ = composedSince_ = cleanSince_ = -1;
            return false;
        }
        const auto fresh = [&](int64_t sample) {
            return sample >= 0 && sample <= in.nowMs && in.nowMs - sample <= kExpiryMs;
        };
        const bool gpuKnown = fresh(in.gpuSampleMs) && std::isfinite(in.gpuUtil) && in.gpuUtil >= 0;
        const bool display = fresh(in.displaySampleMs);
        const bool scanoutKnown = display && std::isfinite(in.refreshHz) && in.refreshHz > 1 &&
            std::isfinite(in.scanoutP95Ms) && in.scanoutP95Ms >= 0;
        const double period = scanoutKnown ? 1000.0 / in.refreshHz : 0;
        const bool composed = in.context.fullscreen && display && in.compositionMode == 0;

        // Each signal must be sustained on its own. A composition change is
        // expected in windowed mode and does not by itself indicate high load.
        const bool gpu = held(gpuSince_, gpuKnown && in.gpuUtil >= 95, in.gpuSampleMs, 4000);
        const bool slow = held(scanoutSince_, scanoutKnown &&
            in.scanoutP95Ms > std::max(3 * period, 10.0), in.displaySampleMs, 4000);
        const bool dwm = held(composedSince_, composed, in.displaySampleMs, 3000);
        const Reason current = gpu ? Reason::GpuUtil : slow ? Reason::ScanoutWait :
            dwm ? Reason::DwmComposition : Reason::None;
        if (current != Reason::None) {
            // Escalate a composition advisory to a pressure warning once,
            // even if load later oscillates while composition stays active.
            const bool pressure = current != Reason::DwmComposition;
            const bool notify = reason_ == Reason::None || (pressure && !pressureNotified_);
            pressureNotified_ |= pressure;
            reason_ = current;
            cleanSince_ = -1;
            return notify;
        }
        if (reason_ == Reason::None) return false;
        const bool missing = reason_ == Reason::GpuUtil ? !gpuKnown :
            reason_ == Reason::ScanoutWait ? !scanoutKnown : !display || in.compositionMode < 0;
        const bool clean = (!gpuKnown || in.gpuUtil < 85) && !composed &&
            (!scanoutKnown || in.scanoutP95Ms < std::max(2 * period, 10.0));
        if (missing || held(cleanSince_, clean, in.nowMs, 25000)) {
            reason_ = Reason::None;
            pressureNotified_ = false;
            cleanSince_ = -1;
        }
        return false;
    }

private:
    static constexpr int64_t kExpiryMs = 2000;
    bool held(int64_t& since, bool condition, int64_t sample, int64_t duration) const {
        if (!condition) { since = -1; return false; }
        // Do not credit a sample captured before a settings or state change.
        if (since < 0) since = lastMs_;
        return sample - since >= duration;
    }
    Context context_{};
    Reason reason_ = Reason::None;
    bool pressureNotified_ = false;
    int64_t lastMs_ = -1, gpuSince_ = -1, scanoutSince_ = -1, composedSince_ = -1, cleanSince_ = -1;
};
} // namespace veyra::engine
