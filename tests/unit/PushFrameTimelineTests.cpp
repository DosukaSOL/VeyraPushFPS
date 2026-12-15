// SPDX-License-Identifier: GPL-3.0-or-later
#include "veyra/diagnostics/PushFrameTimeline.h"
#include "veyra/Log.h"
#include "veyra/engine/PushPerfReport.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <cstdio>
#include <limits>

using namespace veyra::diagnostics;
namespace {
int checks = 0, failed = 0;
void check(bool ok, const char* name) {
    ++checks;
    if (!ok) { ++failed; std::fprintf(stderr, "FAIL %s\n", name); }
}
constexpr uint64_t secret = 8167239501ULL;
constexpr int64_t origin = 783124496658LL;
FrameTraceEvent event(TraceKind kind, int i, int t) {
    FrameTraceEvent e;
    e.kind = kind; e.session = secret;
    e.batch = secret + i; e.fence = secret;
    e.identity = {23, 12, secret + i};
    e.pts100ns = origin; e.host100ns = origin + int64_t(t) * 10000;
    e.providerCallerRva = 754612309;
    return e;
}
QJsonObject row(const QJsonObject& timeline, const char* key, int i) {
    const auto rows = timeline[QLatin1String(key)].toArray();
    return rows.at(i).toObject();
}
}

int main() {
    auto& logger = veyra::Logger::instance();
    for (int i = 0; i < int(FrameTrace::capacity) + 3; ++i)
        logger.recordFrame(event(TraceKind::Ready, i, i));
    const auto tail = logger.frameTraceTail(2);
    check(tail.size() == 2 && tail[0].batch == secret + FrameTrace::capacity + 1 &&
          tail[1].batch == tail[0].batch + 1, "tail wraps in time order");
    check(logger.frameTraceTail(0).empty(), "zero window");
    check(logger.frameTraceTail(FrameTrace::capacity + 1).size() == FrameTrace::capacity, "bounded snapshot");

    const FrameFlowIdentity active{secret, {23, 12, secret}};
    std::vector<FrameTraceEvent> events;
    check(pushFrameTimeline(events, active).isEmpty(), "no false telemetry when idle");
    for (int i = 0; i < 20; ++i) {
        const int t = i * 16 + (i >= 14 ? 30 : 0);
        auto input = event(TraceKind::Submitted, i, t + 3);
        input.captureHost = input.host100ns - 30000;
        input.decodeMs = 1.25f; input.slotWaitMs = .75f; input.milliseconds = 2.0;
        input.fgCandidates = 1;
        if (i == 8) { input.detail = 1; input.fgDecision = TraceFgDecision::AdmissionDenied; }
        else { input.count = 1; input.fgDecision = TraceFgDecision::Evaluated; }
        events.push_back(input);

        auto present = event(TraceKind::Present, i, t + 8 + (i == 8 ? 14 : 0));
        present.presentEndHost = present.host100ns;
        present.presentBeginHost = present.host100ns - 10000;
        present.processHost = input.host100ns - 20000;
        present.readyHost = input.host100ns + 30000;
        present.decodedHost = input.captureHost;
        present.queueDepth = 2;
        events.push_back(present);

        auto gpu = event(TraceKind::Gpu, i, t + 9);
        gpu.batch = 0; gpu.detail = unsigned(GpuStage::Sr); gpu.milliseconds = 2;
        events.push_back(gpu);
        gpu.detail = unsigned(GpuStage::NrLayer0); gpu.milliseconds = 200;
        events.push_back(gpu);
    }
    auto late = event(TraceKind::Gpu, 8, 360);
    late.batch = 0; late.detail = unsigned(GpuStage::FgBatch); late.milliseconds = 28.5;
    events.push_back(late);
    auto invalid = event(TraceKind::Ready, 5, 370); invalid.detail = 1; events.push_back(invalid);
    late.detail = unsigned(GpuStage::Blit); late.milliseconds = std::numeric_limits<double>::infinity();
    events.push_back(late);
    auto stale = event(TraceKind::Present, 22, 380);
    stale.session++; events.push_back(stale); stale.session--;
    stale.identity.epoch++; events.push_back(stale); stale.identity.epoch--;
    stale.identity.settingsRevision++; events.push_back(stale);
    const auto report = pushFrameTimeline(events, active);
    check(report["presents"].toArray().size() == 20 && report["sources"].toArray().size() == 20,
          "exclude other session, epoch and settings");
    check(report["clock"] == "presentReturn" && report["usualPresentGapMs"].toDouble() == 16 &&
          report["hitchLimitMs"].toDouble() == 24, "present-return reference");
    const auto gpu = row(report, "sources", 8);
    check(gpu["gpuMs"].toObject()["fgBatch"].toDouble() == 28.5 &&
          gpu["gpuMs"].toObject()["sr"].toDouble() == 2 && gpu["gpuMs"].toObject().size() == 2,
          "delayed GPU timer joins the right source, ignores nested spans and non-finite values");
    check(gpu["gpuStageOverBudget"].toBool() && !gpu["captureGapHigh"].toBool(true) &&
          row(report, "presents", 8)["hitch"].toBool(), "over-budget stage with steady capture");
    check(gpu["fg"] == "admissionDenied" && gpu["skippedBeforeEval"].toInt() == 1 &&
          row(report, "sources", 5)["invalidGenerated"].toInt() == 1, "admission and invalid generation distinguished");
    const auto capture = row(report, "sources", 14);
    check(capture["captureGapHigh"].toBool() && capture["captureGapMs"].toDouble() == 46 &&
          !capture["gpuStageOverBudget"].toBool(true) && row(report, "presents", 14)["hitch"].toBool(),
          "capture gap with nominal GPU stage");
    const auto present = row(report, "presents", 1);
    check(present["presentMs"].toDouble() == 1 && present["sourceReadyToReturnMs"].toDouble() == 8 &&
          present["processToObservedReadyMs"].toDouble() == 5 && present["readyToPresentMs"].toDouble() == 1 &&
          gpu["slotWaitMs"].toDouble() == .75 && gpu["decodeMs"].toDouble() == 1.25, "software timing stages");
    const auto bytes = QJsonDocument(report).toJson(QJsonDocument::Compact);
    check(QJsonDocument::fromJson(bytes).isObject() && !bytes.contains("81672395") && !bytes.contains("783124") &&
          !bytes.contains("754612309") && !bytes.contains("session") && !bytes.contains("://") && !bytes.contains("\\\\"),
          "JSON contains no session, fence, caller, absolute timestamp, address or path");
    veyra::engine::perfreport::Facts facts;
    facts.gpu = "C:/private/account.json";
    facts.fgMethod = "https://private.example/?key=not-a-key";
    check(pushFrameReport(facts, events, active) == veyra::engine::perfreport::json(facts), "idle report unchanged");
    facts.playing = true;
    auto original = veyra::engine::perfreport::json(facts);
    const auto combined = pushFrameReport(facts, events, active);
    original.resize(original.size() - 3);
    const auto parsed = QJsonDocument::fromJson(QByteArray::fromStdString(combined)).object();
    check(combined.starts_with(original) && parsed["frameTimeline"].toObject() == report &&
          combined.find("private") == std::string::npos, "valid clipboard JSON keeps original keys, order and privacy");
    events.push_back(events.front());
    check(!row(pushFrameTimeline(events, active), "sources", 0).contains("gpuMs"), "ambiguous GPU sample is withheld");

    events.clear();
    for (int i = 0; i < 160; ++i) {
        auto p = event(TraceKind::Present, i / 2, i * 8);
        p.presentEndHost = p.host100ns;
        p.generated = (i % 2) == 0;
        events.push_back(p);
    }
    const auto limited = pushFrameTimeline(events, active);
    const auto first = row(limited, "presents", 0);
    check(limited["presents"].toArray().size() == 120 && first["returnedMs"].toDouble(-1) == 0 &&
          first["generated"].toBool() && !row(limited, "presents", 1)["generated"].toBool(true), "limited mixed output window");
    check(!first.contains("gapMs") && !first.contains("sourceIndex") && !first.contains("presentMs") &&
          !limited.contains("inputBudgetMs"), "missing observations not invented");
    events.clear();
    for (int i = 0; i < 160; ++i) {
        auto input = event(TraceKind::Submitted, i, 16 * i);
        input.captureHost = input.host100ns;
        input.slotWaitMs = 0.5f;
        input.decodeMs = 1.234f;
        events.push_back(input);
        auto p = event(TraceKind::Present, i, 16 * i + 8);
        p.presentEndHost = p.host100ns;
        p.presentBeginHost = p.host100ns - 10000;
        p.processHost = input.host100ns;
        p.decodedHost = input.host100ns;
        p.readyHost = input.host100ns + 20000;
        events.push_back(p);
        for (unsigned stage = 0; stage <= unsigned(GpuStage::VideoHdr); ++stage) {
            auto sample = event(TraceKind::Gpu, i, 16 * i + 9);
            sample.milliseconds = 1.237;
            sample.detail = stage;
            events.push_back(sample);
        }
    }
    const auto dense = pushFrameReport(facts, events, active);
    const auto clipped = QJsonDocument::fromJson(QByteArray::fromStdString(dense)).object()["frameTimeline"].toObject();
    const auto kept = clipped["presents"].toArray().size();
    check(dense.size() <= 48 * 1024 && kept > 5 && kept <= 120 &&
          row(clipped, "presents", 0)["sourceIndex"].toInt(-1) == 0 &&
          row(clipped, "presents", int(kept-1))["sourceIndex"].toInt(-1) == kept-1, "large report keeps valid links and a bounded size");
    std::printf("push_frame_timeline: %d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
