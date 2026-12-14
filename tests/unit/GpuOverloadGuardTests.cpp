// SPDX-License-Identifier: GPL-3.0-or-later
#include "veyra/engine/GpuOverloadGuard.h"
#include <cstdio>
#include <limits>
using Guard = veyra::engine::GpuOverloadGuard;
using Reason = Guard::Reason;

int main() {
    int checks = 0, failures = 0;
    const auto check = [&](bool pass, const char* label) {
        ++checks;
        if (!pass) { ++failures; std::printf("FAIL %s\n", label); }
    };
    Guard guard;
    Guard::Input in{{1, 1, 1, false, 4}, true, 0, 0, 0, 95, -1, 60, -1};
    const auto tick = [&](int seconds) {
        in.nowMs = in.gpuSampleMs = in.displaySampleMs = seconds * 1000;
        return guard.update(in);
    };
    for (int t = 0; t < 4; ++t) check(!tick(t), "short load peak ignored");
    in.gpuUtil = 94;
    check(!tick(4), "a cold sample breaks the run");
    in.gpuUtil = 96;
    for (int t = 5; t < 9; ++t) check(!tick(t), "four full seconds required");
    check(tick(9) && guard.reason() == Reason::GpuUtil, "sustained load warns once");
    check(!tick(10), "second notification suppressed");
    in.gpuUtil = 85;
    for (int t = 11; t < 40; ++t) tick(t);
    check(guard.reason() == Reason::GpuUtil, "hysteresis at 85 percent");
    in.gpuUtil = 84;
    for (int t = 40; t < 65; ++t) tick(t);
    check(guard.reason() == Reason::GpuUtil, "24 seconds is too early to re-arm");
    check(!tick(65) && guard.reason() == Reason::None, "25 seconds clear");
    in.gpuUtil = 100;
    for (int t = 66; t < 70; ++t) tick(t);
    check(tick(70), "new warning after recovery");
    in.context.priority = 2;
    check(!tick(71) && guard.reason() == Reason::None, "manual choice resets the guard");
    for (int t = 72; t <= 77; ++t) { in.nowMs = t * 1000; guard.update(in); }
    check(guard.reason() == Reason::None, "stale hot snapshots never trigger");
    in.gpuUtil = -1;
    in.compositionMode = 0;
    for (int t = 78; t < 84; ++t) tick(t);
    check(guard.reason() == Reason::None, "normal DWM window composition ignored");
    in.context.fullscreen = true;
    for (int t = 84; t < 87; ++t) tick(t);
    check(tick(87) && guard.reason() == Reason::DwmComposition, "sustained fullscreen composition");
    in.context.session++;
    in.compositionMode = -1;
    in.scanoutP95Ms = 50;
    for (int t = 88; t < 94; ++t) tick(t);
    check(guard.reason() == Reason::None, "three periods is the boundary");
    in.scanoutP95Ms = 51;
    for (int t = 94; t < 98; ++t) tick(t);
    in.steady = false;
    for (int t = 98; t < 105; ++t) tick(t);
    in.steady = true;
    for (int t = 105; t < 109; ++t) tick(t);
    check(guard.reason() == Reason::None, "transition time is excluded");
    check(tick(109) && guard.reason() == Reason::ScanoutWait, "slow fresh scanout samples");
    in.context.revision++;
    in.scanoutP95Ms = 10;
    in.refreshHz = 360;
    in.gpuUtil = std::numeric_limits<double>::quiet_NaN();
    for (int t = 110; t < 117; ++t) tick(t);
    check(guard.reason() == Reason::None, "10 ms floor at high refresh");
    in.refreshHz = 0;
    in.scanoutP95Ms = 1000;
    for (int t = 117; t < 122; ++t) tick(t);
    check(guard.reason() == Reason::None, "unknown refresh skips the delay rule");
    in.gpuUtil = 100;
    for (int t = 122; t < 126; ++t) tick(t);
    check(!tick(132), "unobserved time does not count");
    check(in.context.priority == 2, "manual priority unchanged");
    in.context.session++;
    in.compositionMode = 0;
    in.gpuUtil = 100;
    for (int t = 140; t < 143; ++t) tick(t);
    check(tick(143) && guard.reason() == Reason::DwmComposition, "composed in fullscreen");
    check(tick(144) && guard.reason() == Reason::GpuUtil, "pressure warning follows composition");
    in.gpuUtil = 92;
    tick(145);
    in.gpuUtil = 99;
    for (int t = 146; t < 150; ++t) tick(t);
    check(!tick(150) && guard.reason() == Reason::GpuUtil, "no repeated warning while oscillating");
    in.context.adapter++;
    check(!tick(151) && guard.reason() == Reason::None, "adapter change resets the warning");
    std::printf("%s %d GPU advisory checks, %d failures\n", failures ? "FAIL" : "OK", checks, failures);
    return failures ? 1 : 0;
}
