// SPDX-License-Identifier: GPL-3.0-only
// Adapted from Veyra MappedController (d4f731fe) for PushFPS's two-slot Mixer.
#pragma once
#include "PushKbm.h"

namespace veyra::remoteplay::kbm {

inline Map drivingMap() {
    auto map = presetMap(Preset::Gta6);
    map[std::size_t(Control::MoveUp)] = {};
    map[std::size_t(Control::MoveDown)] = {};
    map[std::size_t(Control::R2)] = {'W', kMouseLeft};
    map[std::size_t(Control::L2)] = {'S', kMouseRight};
    return map;
}

// Only a new, stable trigger state may override a manual choice. A held
// shortcut or a resubmitted identical effect cannot bounce the layout back.
class ConsoleProfiles {
public:
    static constexpr std::uint16_t toggleKey = 0x75, calibrateKey = 0x76; // F6 / F7
    void configure(Settings foot, Settings car, bool enabled, bool startDriving, bool autoTrigger) {
        walk_ = clean(foot);
        car.on = walk_.on;
        car.release = walk_.release;
        car_ = clean(car);
        enabled_ = enabled;
        initial_ = enabled && startDriving;
        automatic_ = enabled && autoTrigger;
        reset();
    }
    void reset() {
        driving_ = initial_;
        last_ = applied_ = pending_ = -1;
        calibration_ = -1;
    }
    bool driving() const { return driving_; }
    const Settings& active() const { return driving_ ? car_ : walk_; }
    bool shortcut(std::uint16_t key) const {
        if (!enabled_ || key == walk_.release || (key != toggleKey && key != calibrateKey)) return false;
        for (const auto* s : {&walk_, &car_})
            for (const auto& binding : s->map)
                if (binding[0] == key || binding[1] == key) return false;
        return true;
    }
    void toggle() {
        if (!enabled_) return;
        driving_ = !driving_;
        applied_ = last_;
        pending_ = -1;
        calibration_ = -1;
    }
    void observe(const ControllerFeedback& f, std::int64_t us) {
        if (!automatic_ || !f.triggers || calibration_ >= 0) return;
        const auto l = f.leftTrigger[0], r = f.rightTrigger[0];
        const int hint = l == 0x21 || r == 0x21 ? 1 : l == 0x05 && r == 0x05 ? 0 : -1;
        if (hint < 0) { pending_ = -1; return; }
        last_ = hint;
        if (hint == applied_) { pending_ = -1; return; }
        if (pending_ != hint) { pending_ = hint; since_ = us; }
    }
    bool update(std::int64_t us) {
        if (pending_ < 0 || us < since_ || us - since_ < 150000) return false;
        const bool prev = driving_;
        driving_ = pending_ == 1;
        applied_ = pending_;
        pending_ = -1;
        return driving_ != prev;
    }
    // While explicitly held, ramp by 1% per 160 ms. Release at the first
    // visible movement. No session, focus loss or timeout leaves a stick held.
    void calibrate(std::int64_t us) { calibration_ = us; pending_ = -1; }
    int sample(std::int64_t us) {
        if (calibration_ < 0) return -1;
        if (us < calibration_ || us - calibration_ >= 8160000) { calibration_ = -1; return -1; }
        return int((us - calibration_) / 160000);
    }
    int finishCalibration(std::int64_t us) {
        const int value = sample(us);
        calibration_ = -1;
        return value;
    }
private:
    Settings walk_, car_;
    bool enabled_ = false, initial_ = false, driving_ = false, automatic_ = false;
    int last_ = -1, applied_ = -1, pending_ = -1;
    std::int64_t since_ = 0, calibration_ = -1;
};
} // namespace veyra::remoteplay::kbm
