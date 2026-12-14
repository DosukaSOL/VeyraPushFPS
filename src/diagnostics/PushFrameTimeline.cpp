// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from Likely7/Veyra-NRVideo, FrameAnalysis.cpp at 19e11bcd and
// privacy changes at 9fd7c244. Use the existing PushFPS trace and clipboard
// report instead of opening files or collecting diagnostic log text.
#include "veyra/diagnostics/PushFrameTimeline.h"
#include "veyra/engine/PushPerfReport.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <cmath>
#include <map>
#include <numeric>

namespace veyra::diagnostics {
namespace {
constexpr size_t maxRows = 120;
constexpr size_t maxReportBytes = 48 * 1024; // Leave room for the user's description beside the JSON.
using Events = std::vector<const FrameTraceEvent*>;
using Key = std::pair<uint64_t, uint64_t>; // source, batch within one epoch and revision

double ms(int64_t end, int64_t start) {
    return start > 0 && end >= start ? double(end - start) / 10000.0 : -1;
}
void measured(QJsonObject& row, const char* key, double value) {
    if (value >= 0 && std::isfinite(value))
        row.insert(QLatin1String(key), std::round(value * 1000.0) / 1000.0);
}
double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    return (values[(values.size() - 1) / 2] + values[values.size() / 2]) * 0.5;
}
struct Cadence { double usual = -1, limit = -1; };
// Use the upstream 12-interval blocks to tolerate alternating short and
// long gaps. With only a few observations there is no reliable reference.
Cadence cadence(const Events& events, int64_t FrameTraceEvent::*stamp, bool mixed = false) {
    std::vector<double> values;
    for (size_t i = 1; i < events.size(); ++i) {
        const auto gap = ms(events[i]->*stamp, events[i-1]->*stamp);
        if (gap > 0) values.push_back(gap);
    }
    if (values.size() < 5) return {};
    constexpr size_t block = 12;
    std::vector<double> blocks;
    if (values.size() >= block * 5) {
        for (size_t i = 0; i + block <= values.size(); i += block)
            blocks.push_back(std::accumulate(values.begin() + i, values.begin() + i + block, 0.0) / block);
    }
    const double typical = median(blocks.empty() ? values : blocks);
    double limit = std::max(1.5 * typical, typical + 4.0);
    if (mixed) {
        std::sort(values.begin(), values.end());
        const auto p90 = values[(values.size() * 9 - 1) / 10];
        limit = std::max(limit, std::min(p90, 1.5 * typical) + 1.0);
    }
    return {typical, limit};
}
const char* decisionName(TraceFgDecision decision) {
    switch (decision) {
    case TraceFgDecision::Evaluated: return "evaluated";
    case TraceFgDecision::HistoryReset: return "historyReset";
    case TraceFgDecision::BudgetSeed: return "budgetSeed";
    case TraceFgDecision::Reduced: return "reduced";
    case TraceFgDecision::BudgetFast: return "budgetFast";
    case TraceFgDecision::AdmissionDenied: return "admissionDenied";
    case TraceFgDecision::Skipped: return "skippedBeforeEval";
    default: return "none";
    }
}
// Only top-level spans. FG batch and individual evaluations can overlap.
// Never sum them, nor attribute a nested node timer to an unrelated stage.
const char* stageName(uint32_t detail) {
    switch (GpuStage(detail)) {
    case GpuStage::Color: return "color";
    case GpuStage::Sr: return "sr";
    case GpuStage::Flow: return "flow";
    case GpuStage::Nr: return "nr";
    case GpuStage::Residual: return "residual";
    case GpuStage::Fg1: return "fg1";
    case GpuStage::Fg2: return "fg2";
    case GpuStage::Fg3: return "fg3";
    case GpuStage::Fg4: return "fg4";
    case GpuStage::Fg5: return "fg5";
    case GpuStage::Fg6: return "fg6";
    case GpuStage::Fg7: return "fg7";
    case GpuStage::FgBatch: return "fgBatch";
    case GpuStage::Blit: return "blit";
    case GpuStage::VideoHdr: return "videoHdr";
    default: return nullptr;
    }
}
struct Batch {
    QJsonObject spans;
    double peakMs = -1;
    int invalid = -1, cancelled = -1;
};

QJsonObject timelineFor(const std::vector<FrameTraceEvent>& events,
                        const FrameFlowIdentity& active, size_t rowLimit) {
    if (!active.sessionId) return {};
    Events sources, presents;
    int64_t start = INT64_MAX;
    for (auto i = events.rbegin(); i != events.rend(); ++i) {
        if (!active.sameWindow(i->session, i->identity) || i->host100ns <= 0) continue;
        if (i->kind == TraceKind::Submitted && sources.size() < rowLimit) sources.push_back(&*i);
        else if (i->kind == TraceKind::Present && presents.size() < rowLimit) presents.push_back(&*i);
        else continue;
        start = std::min(start, i->host100ns);
        if (sources.size() == rowLimit && presents.size() == rowLimit) break;
    }
    if (sources.empty() && presents.empty()) return {};
    std::reverse(sources.begin(), sources.end());
    std::reverse(presents.begin(), presents.end());

    std::map<Key, int> index;
    std::map<uint64_t, int> uniqueSource;
    std::vector<Batch> batches(sources.size());
    for (size_t i = 0; i < sources.size(); ++i) {
        const auto& e = *sources[i];
        index[{e.identity.sourceFrameId, e.batch}] = int(i);
    }
    // A GPU timestamp can be delivered after several other frames. It has
    // no batch number. Do not guess if a source was submitted more than once.
    for (const auto& e : events) {
        if (e.kind != TraceKind::Submitted || !active.sameWindow(e.session, e.identity)) continue;
        const auto match = index.find({e.identity.sourceFrameId, e.batch});
        auto [it, inserted] = uniqueSource.emplace(e.identity.sourceFrameId, match == index.end() ? -1 : match->second);
        if (!inserted) it->second = -1;
    }
    for (const auto& e : events) {
        if (!active.sameWindow(e.session, e.identity)) continue;
        if (e.kind == TraceKind::Gpu) {
            const auto it = uniqueSource.find(e.identity.sourceFrameId);
            const auto* stage = stageName(e.detail);
            if (it == uniqueSource.end() || it->second < 0 || !stage || e.milliseconds < 0 || !std::isfinite(e.milliseconds)) continue;
            auto& b = batches[it->second];
            b.peakMs = std::max(b.peakMs, e.milliseconds);
            measured(b.spans, stage, std::max(b.spans.value(QLatin1String(stage)).toDouble(), e.milliseconds));
        } else if (e.kind == TraceKind::Ready || e.kind == TraceKind::Cancelled) {
            const auto match = index.find({e.identity.sourceFrameId, e.batch});
            if (match == index.end()) continue;
            if (e.kind == TraceKind::Ready) batches[match->second].invalid = int(e.detail);
            else batches[match->second].cancelled = int(e.count);
        }
    }

    const bool mixed = std::any_of(presents.begin(), presents.end(), [](auto* e) { return e->generated; });
    const auto output = cadence(presents, &FrameTraceEvent::presentEndHost, mixed);
    const auto capture = cadence(sources, &FrameTraceEvent::captureHost);
    const auto submit = cadence(sources, &FrameTraceEvent::host100ns);
    const auto inputBudget = capture.usual > 0 ? capture.usual : submit.usual;
    QJsonObject result{{"schema", 1}, {"clock", "presentReturn"}};
    measured(result, "usualPresentGapMs", output.usual);
    measured(result, "hitchLimitMs", output.limit);
    measured(result, "usualCaptureGapMs", capture.usual);
    measured(result, "captureGapLimitMs", capture.limit);
    measured(result, "inputBudgetMs", inputBudget);
    QJsonArray sourceRows, presentRows;
    for (size_t i = 0; i < sources.size(); ++i) {
        const auto& e = *sources[i];
        const auto& b = batches[i];
        QJsonObject row{{"fg", QLatin1String(decisionName(e.fgDecision))},
                        {"candidates", int(e.fgCandidates)}, {"evaluated", int(e.count)},
                        {"skippedBeforeEval", int(e.detail)}, {"skippedForReset", int(e.fgResetSkipped)}};
        measured(row, "submittedMs", ms(e.host100ns, start));
        measured(row, "decodeMs", e.decodeMs);
        measured(row, "submitMs", e.milliseconds);
        measured(row, "slotWaitMs", e.slotWaitMs);
        if (i > 0) {
            const auto gap = ms(e.captureHost, sources[i-1]->captureHost);
            measured(row, "captureGapMs", gap);
            if (capture.limit > 0 && gap >= 0) row.insert("captureGapHigh", gap > capture.limit);
        }
        if (b.invalid >= 0) row.insert("invalidGenerated", b.invalid);
        if (b.cancelled >= 0) row.insert("cancelled", b.cancelled);
        if (!b.spans.isEmpty()) {
            row.insert("gpuMs", b.spans);
            if (inputBudget > 0) row.insert("gpuStageOverBudget", b.peakMs > inputBudget);
        }
        sourceRows.append(row);
    }
    for (size_t i = 0; i < presents.size(); ++i) {
        const auto& e = *presents[i];
        QJsonObject row{{"generated", e.generated}, {"subframe", int(e.detail)}, {"queue", int(e.queueDepth)}};
        const auto match = index.find({e.identity.sourceFrameId, e.batch});
        if (match != index.end()) row.insert("sourceIndex", match->second);
        measured(row, "returnedMs", ms(e.presentEndHost, start));
        measured(row, "presentMs", ms(e.presentEndHost, e.presentBeginHost));
        measured(row, "processToObservedReadyMs", ms(e.readyHost, e.processHost));
        measured(row, "readyToPresentMs", ms(e.presentBeginHost, e.readyHost));
        measured(row, "sourceReadyToReturnMs", ms(e.presentEndHost, e.decodedHost));
        if (i > 0) {
            const double gap = ms(e.presentEndHost, presents[i-1]->presentEndHost);
            measured(row, "gapMs", gap);
            if (output.limit > 0 && gap >= 0) row.insert("hitch", gap > output.limit);
        }
        presentRows.append(row);
    }
    result.insert("sources", sourceRows);
    result.insert("presents", presentRows);
    return result;
}
}

QJsonObject pushFrameTimeline(const std::vector<FrameTraceEvent>& events,
                              const FrameFlowIdentity& active) {
    return timelineFor(events, active, maxRows);
}

std::string pushFrameReport(const engine::perfreport::Facts& facts,
                            const std::vector<FrameTraceEvent>& events,
                            const FrameFlowIdentity& active) {
    auto report = engine::perfreport::json(facts);
    // Keep the schema-1 report byte-for-byte, including key order and integer
    // precision. The only extension is generated here from numeric events.
    if (!facts.playing || !report.ends_with("\n}\n")) return report;
    // A heavily instrumented session can outgrow a pasteable issue report.
    // Rebuild the most recent rows together so every sourceIndex stays valid.
    for (size_t rows = maxRows; rows >= 6; rows /= 2) {
        const auto timeline = timelineFor(events, active, rows);
        if (timeline.isEmpty()) break;
        const auto bytes = QJsonDocument(timeline).toJson(QJsonDocument::Compact);
        if (report.size() + size_t(bytes.size()) + 32 > maxReportBytes) continue;
        report.resize(report.size() - 3);
        report += ",\n  \"frameTimeline\": ";
        report += bytes.toStdString();
        report += "\n}\n";
        break;
    }
    return report;
}
}
