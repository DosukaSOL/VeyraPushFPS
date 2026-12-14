#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
#include "veyra/diagnostics/FrameMetrics.h"
#include "veyra/diagnostics/FrameTrace.h"
#include <QJsonObject>
#include <string>

namespace veyra::engine::perfreport { struct Facts; }

namespace veyra::diagnostics {
// On demand only. Keep a bounded window of the active session, epoch and
// settings revision. The public representation contains relative times,
// counts, booleans and fixed labels. Missing observations are omitted.
QJsonObject pushFrameTimeline(const std::vector<FrameTraceEvent>& events,
                              const FrameFlowIdentity& active);
std::string pushFrameReport(const engine::perfreport::Facts& facts,
                            const std::vector<FrameTraceEvent>& events,
                            const FrameFlowIdentity& active);
}
