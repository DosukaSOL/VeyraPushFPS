#include "../../src/ui/QmlPlayerBridge_p.h"
#include <QApplication>
#include <QThread>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <system_error>

namespace veyra::ui {
struct CaptureQueryBridgeTest {
    static int run(QmlPlayerBridge& bridge) {
        auto& state = *bridge.impl_;
        bool ok = true;
        auto check = [](bool ok, const char* message) {
            std::cout << (ok ? "PASS " : "FAIL ") << message << '\n';
            return ok;
        };

        using Reply = QmlPlayerBridge::Impl::CaptureQuery;
        const source::CaptureFormat nv{.index=2, .width=3840, .height=2160, .fps=60,
            .label=L"4K60 NV12", .key=L"nv12-4k", .pixel=L"NV12"};
        const source::CaptureFormat pq{.index=1, .width=3840, .height=2160, .fps=60,
            .label=L"4K60 P010", .key=L"p010-4k", .pixel=L"P010"};
        const source::CaptureDevice audio{L"Mic", L"audio-A", false, false};
        const source::CaptureDevice other{L"Mic", L"audio-B", false, true};
        state.captureVideo = {{L"Device", L"video-A"}, {L"Device", L"video-B"}};
        state.captureAudio = {audio, other};
        const auto choose = [&](int index, const source::CaptureFormat& f, unsigned color) {
            state.captureDevice = state.captureVideo[index].path;
            state.captureFormatList = {f};
            state.captureResolutionChoice = source::captureResolutionId(f);
            state.captureRateChoice = source::captureFrameRateGroupId(f);
            state.captureFormatKey = f.key;
            state.captureColor = color;
            state.captureFps = 60.0;
            state.captureAudioChoice = index;
            state.captureAudioChannels = index ? 0 : 6;
        };
        choose(0, nv, 3); // Switch, SDR Rec.709
        bridge.setCaptureForceSdr(true);
        ok &= check(!bridge.saveCaptureProfile("  ") && bridge.saveCaptureProfile(" Switch ") &&
                    bridge.saveCaptureProfile("Switch"), "same trimmed name updates one profile");
        choose(1, pq, 1); // PS5, HDR10 PQ
        bridge.setCaptureForceSdr(false);
        ok &= check(bridge.saveCaptureProfile("PS5"), "save a second card with P010 and a different endpoint");
        state.prefs.clear();
        state.loadPrefs();
        ok &= check(bridge.captureProfiles().size() == 2, "both profiles reload from disk");
        const auto reply = [&](QString name, Reply q) {
            std::promise<Reply> next;
            state.captureQuery = next.get_future();
            state.captureBusy = true;
            state.captureQueryKind = 5;
            state.loadingCaptureProfile = name;
            q.kind = 5;
            next.set_value(std::move(q));
            bridge.tickCapture();
        };
        Reply q;
        q.device = L"video-A";
        q.video = {state.captureVideo[1], state.captureVideo[0]};
        q.audio = {other, audio};
        q.formats.assign(651, pq);
        q.formats.push_back(nv);
        reply("Switch", q);
        ok &= check(state.captureDevice == L"video-A" && state.captureFormatKey == nv.key &&
                    state.captureAudioChoice == 1 && state.captureColor == 3 && bridge.captureForceSdr() &&
                    state.captureFps == 60 &&
                    state.captureAudioChannels == 6, "reordered duplicate names and 652 modes resolve by saved keys");
        q.device = L"video-B";
        q.audio = {audio};
        reply("PS5", q);
        ok &= check(state.captureDevice == L"video-A" && state.captureFormatKey == nv.key,
                    "missing audio does not silently select another device");
        q.audio = {other, audio};
        q.formats = {nv};
        reply("PS5", q);
        ok &= check(state.captureDevice == L"video-A" && state.captureColor == 3 && bridge.captureForceSdr(),
                    "missing P010 mode leaves previous selection intact");
        q.formats = {pq};
        reply("PS5", q);
        ok &= check(state.captureDevice == L"video-B" && state.captureFormatKey == pq.key &&
                    state.captureAudioChoice == 0 && state.captureColor == 1 && !bridge.captureForceSdr(),
                    "second profile restores P010, HDR10 PQ and matching audio");
        ok &= check(bridge.removeCaptureProfile("PS5") && !bridge.loadCaptureProfile("PS5") &&
                    bridge.captureProfiles().size() == 1, "removing a profile preserves the other");
        return ok ? 0 : 1;
    }
};
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    if (app.arguments().size() != 2) return 2;
    const std::filesystem::path profile(app.arguments().at(1).toStdWString());
    std::error_code error;
    if (!profile.is_absolute() || !std::filesystem::create_directory(profile, error)) return 2;
    auto engine = std::make_unique<veyra::engine::EngineController>();
    veyra::ui::QmlPlayerBridge bridge(*engine, profile);
    return veyra::ui::CaptureQueryBridgeTest::run(bridge);
}
