// SPDX-License-Identifier: GPL-3.0-only
#include "veyra/xbox/VideoLossRecovery.h"

#include <algorithm>

namespace veyra::xbox {
namespace {
constexpr unsigned kMaxNackRounds = 4;
constexpr auto kNackInterval = std::chrono::milliseconds(15);
constexpr size_t kMaxNackSeqsPerPacket = 17; // RFC 4585 FCI fields per RTCP packet
constexpr size_t kMaxBufferedFrames = 8;

int32_t seqDelta(uint16_t a, uint16_t b) { return int32_t(int16_t(a - b)); }
} // namespace

VideoLossRecovery::VideoLossRecovery(std::chrono::milliseconds maxWait, size_t maxBufferedPackets)
    : maxWait_(maxWait), maxBufferedPackets_(maxBufferedPackets) {}

LossRecoveryStats VideoLossRecovery::stats() const {
    std::lock_guard lock(mutex_);
    return stats_;
}

uint32_t VideoLossRecovery::unwrap(Frame& frame, uint16_t seq) const {
    if (!frame.haveBase) {
        frame.baseSeq = 65536u + seq; // allow an earlier packet across 65535 -> 0
        frame.baseRaw = seq;
        frame.haveBase = true;
        return frame.baseSeq;
    }
    // Extend relative to the frame's first packet. A signed 16-bit delta from the
    // base raw sequence handles one wrap in either direction; the span inside a
    // single frame is far below 32768 packets.
    const int32_t delta = seqDelta(seq, frame.baseRaw);
    return uint32_t(int64_t(frame.baseSeq) + delta);
}

bool VideoLossRecovery::frameComplete(const Frame& frame) {
    if (frame.packets.empty() || !frame.markerSeen || !frame.headKnown || !frame.headArrived) return false;
    // The run must start at the frame's true head and be contiguous to the marker.
    if (frame.packets.begin()->first != frame.headSeq) return false;
    uint32_t expected = frame.headSeq;
    for (const auto& [seq, packet] : frame.packets) {
        if (seq != expected) return false;
        ++expected;
    }
    const auto& last = frame.packets.rbegin()->second;
    const auto* header = reinterpret_cast<const rtc::RtpHeader*>(last.message->data());
    return header->marker() != 0;
}

void VideoLossRecovery::sendNacks(Frame& frame, const rtc::message_callback& send, uint32_t ssrc) {
    if (!frame.gapOpen || frame.nackRounds >= kMaxNackRounds) return;
    const auto now = Clock::now();
    if (frame.nackRounds > 0 && now - frame.lastNack < kNackInterval) return;

    // Collect missing sequences from the true head to the highest received.
    std::vector<uint16_t> missing;
    if (!frame.headKnown || frame.packets.empty()) return;
    uint32_t expected = frame.headSeq;
    // A discontinuity is not thousands of packets to retransmit. Wait for a
    // fresh complete frame and let the decoder request a keyframe if needed.
    if (frame.packets.rbegin()->first - expected > maxBufferedPackets_) return;
    for (const auto& [seq, packet] : frame.packets) {
        while (seq > expected) {
            if (frame.requested.insert(expected).second || frame.nackRounds > 0)
                missing.push_back(uint16_t(expected));
            ++expected;
        }
        ++expected;
    }
    // A missing tail (marker seen but holes before it) is covered above; if the
    // marker itself is lost we cannot know the tail, the wait window handles it.
    if (missing.empty()) return;

    for (size_t offset = 0; offset < missing.size(); offset += kMaxNackSeqsPerPacket) {
        const size_t count = std::min(kMaxNackSeqsPerPacket, missing.size() - offset);
        const size_t size = rtc::RtcpNack::Size(unsigned(count));
        auto buffer = std::make_shared<rtc::Message>(size, rtc::Message::Control);
        std::fill(buffer->begin(), buffer->end(), std::byte{0});
        auto* nack = reinterpret_cast<rtc::RtcpNack*>(buffer->data());
        nack->preparePacket(ssrc, unsigned(count));
        unsigned fciCount = 0;
        uint16_t fciPid = 0;
        for (size_t i = 0; i < count; ++i)
            nack->addMissingPacket(&fciCount, &fciPid, missing[offset + i]);
        send(buffer);
        ++stats_.nacksSent;
    }
    frame.lastNack = now;
    ++frame.nackRounds;
}

void VideoLossRecovery::flushFrame(Frame& frame, rtc::message_vector& out, bool complete) {
    if (complete) {
        // Hand the packets to the depacketizer in sequence order, one message each;
        // it reassembles by timestamp/marker exactly as with live traffic.
        for (auto& [seq, packet] : frame.packets)
            out.push_back(std::move(packet.message));
    } else {
        ++stats_.framesDropped;
    }
    bufferedPackets_ -= frame.packets.size();
    if (retired_.size() >= kMaxBufferedFrames * 2) retired_.erase(retired_.begin());
    retired_.push_back(frame.timestamp);
}

void VideoLossRecovery::incoming(rtc::message_vector& messages, const rtc::message_callback& send) {
    std::lock_guard lock(mutex_);
    rtc::message_vector result;
    const auto now = Clock::now();

    for (auto& message : messages) {
        if (message->type != rtc::Message::Binary || message->size() < sizeof(rtc::RtpHeader)) {
            result.push_back(std::move(message)); // RTCP and runt packets pass through
            continue;
        }
        const auto* header = reinterpret_cast<const rtc::RtpHeader*>(message->data());
        if (header->version() != 2) {
            result.push_back(std::move(message));
            continue;
        }
        const uint16_t seq = header->seqNumber();
        const uint32_t timestamp = header->timestamp();
        if (haveSeq_ && lastSsrc_ != header->ssrc()) {
            frames_.clear();
            order_.clear();
            retired_.clear();
            bufferedPackets_ = 0;
            haveSeq_ = false;
        }
        if (std::find(retired_.begin(), retired_.end(), timestamp) != retired_.end()) {
            ++stats_.framesLate;
            continue;
        }
        lastSsrc_ = header->ssrc();
        ++stats_.packetsReceived;

        // Global ordering: a packet older than the previous one arrived out of order.
        const bool hadSeq = haveSeq_;
        const uint16_t prevSeq = lastSeq_;
        if (haveSeq_ && seqDelta(seq, lastSeq_) < 0) ++stats_.packetsReordered;
        if (!haveSeq_ || seqDelta(seq, lastSeq_) > 0) { lastSeq_ = seq; haveSeq_ = true; }

        auto it = frames_.find(timestamp);
        bool createdThisPacket = false;
        if (it == frames_.end()) {
            createdThisPacket = true;
            Frame frame;
            frame.timestamp = timestamp;
            frame.firstArrival = now;
            // Head inference happens after unwrap below (needs the extended base).
            it = frames_.emplace(timestamp, std::move(frame)).first;
            order_.push_back(timestamp);
        }
        Frame& frame = it->second;
        const uint32_t unwrapped = unwrap(frame, seq);
        const bool marker = header->marker() != 0;
        const bool retransmitted = frame.gapOpen && frame.requested.count(unwrapped) > 0;
        if (frame.packets.emplace(unwrapped, Packet{std::move(message), now}).second) {
            ++bufferedPackets_;
            if (retransmitted) ++stats_.packetsRecovered;
        }
        if (marker) frame.markerSeen = true;

        // Head inference at frame creation when a global anchor exists. Frames
        // created without an anchor (session start) are resolved in the end-of-batch
        // pass below, once all their packets are buffered.
        if (!frame.headKnown && hadSeq && createdThisPacket) {
            const int32_t delta = seqDelta(seq, prevSeq);
            if (delta <= 1) {
                frame.headSeq = unwrapped;
                frame.headKnown = true;
            } else {
                frame.headSeq = uint32_t(int64_t(unwrapped) - (delta - 1));
                frame.headKnown = true;
            }
        }
        if (frame.headKnown && frame.packets.count(frame.headSeq)) frame.headArrived = true;

        // Hole state: with the true head known, any gap from head to the highest
        // received packet is a real loss worth NACKing.
        bool hole = false;
        if (frame.headKnown) {
            uint32_t expected = frame.headSeq;
            for (const auto& [s, p] : frame.packets) {
                if (s != expected) { hole = true; break; }
                ++expected;
            }
            if (!hole && frame.markerSeen && expected != frame.packets.rbegin()->first + 1) hole = true;
        }
        if (hole) {
            if (!frame.gapOpen) frame.gapOpen = true;
            sendNacks(frame, send, lastSsrc_);
        } else {
            frame.gapOpen = false;
            frame.requested.clear();
            frame.nackRounds = 0;
        }

    }

    // End of batch: resolve frames created without a global anchor (session start).
    for (const auto timestamp : order_) {
        auto& frame = frames_.at(timestamp);
        if (!frame.headKnown && !frame.packets.empty()) {
            const uint32_t lowest = frame.packets.begin()->first;
            const uint32_t highest = frame.packets.rbegin()->first;
            bool contiguous = true;
            uint32_t expected = lowest;
            for (const auto& [s, p] : frame.packets) {
                if (s != expected) { contiguous = false; break; }
                ++expected;
            }
            const bool runToMarker = contiguous && frame.markerSeen && expected == highest + 1;
            if (runToMarker) {
                frame.headSeq = lowest;
                frame.headKnown = true;
            } else if (frame.markerSeen && haveSeq_) {
                const int32_t highDelta = seqDelta(uint16_t(highest), lastSeq_);
                if (highDelta == 0) {
                    frame.headSeq = lowest;
                    frame.headKnown = true;
                }
            }
            if (frame.headKnown && frame.packets.count(frame.headSeq)) frame.headArrived = true;
        }
        if (frame.headKnown && !frameComplete(frame)) {
            uint32_t expected = frame.headSeq;
            for (const auto& [seq, packet] : frame.packets) {
                if (seq != expected++) {
                    if (!frame.gapOpen) frame.gapOpen = true;
                    sendNacks(frame, send, lastSsrc_);
                    break;
                }
            }
        }
    }

    // Release strictly in order. A complete P frame must not pass an earlier
    // frame that is still awaiting retransmission. The deadline starts on
    // first arrival so a shifting gap cannot keep the queue blocked.
    while (!order_.empty()) {
        auto& frame = frames_.at(order_.front());
        const bool complete = frameComplete(frame);
        const bool expired = now - frame.firstArrival >= maxWait_;
        const bool overBudget = bufferedPackets_ > maxBufferedPackets_ || order_.size() > kMaxBufferedFrames;
        if (!complete && !expired && !overBudget) break;
        flushFrame(frame, result, complete);
        frames_.erase(order_.front());
        order_.erase(order_.begin());
    }
    messages.swap(result);
}

} // namespace veyra::xbox
