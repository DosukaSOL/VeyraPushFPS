// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL and the PushFPS contributors. Part of PushFPS, a modified version of Veyra.
// PushFPS Live HUD Lock, step 1 (pipeline/PushHudLock.h): per pixel, how long it has stayed the
// same (x, 0..1) and how much contrast it has with its neighbours (y, a held maximum that fades).
// PushFPS 4.0: beside them, whether the pixel is the same in this pair of real frames at the tight
// tolerance the still rule uses (z, 1 or 0; pipeline/PushHudStill.h).
// Motion evidence adapted from Veyra 079b7f62. z stays dedicated to PushFPS Still.
#include "HudLockWeight.hlsli"
Texture2D<float4> currentTex : register(t0);
Texture2D<float4> previousTex : register(t1);
RWTexture2D<float4> stateTex : register(u0);
cbuffer Constants : register(b0) {
    uint width, height, reset, outputMode; // 0 sRGB, 1 scRGB (linear), 2 PQ
    uint lockOn, pad1, pad2, pad3;         // lockOn 0: only the still rule runs, and only z is worked out
};
// A roughly perceptual value: sRGB and PQ are already encoded; scRGB is linear (1 = 80 nits).
float3 perceptual(float3 v) { return outputMode == 1 ? sqrt(max(v, 0) / 2.5) : v; }
float luma(float3 v) { return dot(v, float3(0.2126, 0.7152, 0.0722)); }
float3 at(int2 p) { return perceptual(currentTex[clamp(p, int2(0, 0), int2(width - 1, height - 1))].rgb); }

// 1/0.06: about 38 frames (1.3 s at 30 FPS) to reach 0.9 from zero.
static const float kRise = 0.06;
static const float kStill = 0.02;   // largest channel change still counted as the same pixel
static const float kFade = 0.97;    // held contrast fades about 3 % per frame
static const float kPairStill = 2.0 / 255.0 + 1e-4;   // hudstill::kPairStill

[numthreads(16, 16, 1)]
void main(uint3 id : SV_DispatchThreadID) {
    if (id.x >= width || id.y >= height) return;
    if (reset != 0) { stateTex[id.xy] = float4(0, 0, 0, 0); return; }
    const int2 p = int2(id.xy);
    const float3 c = at(p);
    const float3 d = abs(c - perceptual(previousTex[id.xy].rgb));
    const float change = max(d.r, max(d.g, d.b));
    const float same = change <= kPairStill ? 1.0 : 0.0;
    // The still rule alone needs neither the neighbours nor what the state held: four reads of the
    // frame and one of the state less for every pixel (the rule is on for everyone, the lock is a choice).
    if (lockOn == 0 || !inHudLockCorner(id.xy, width, height)) { stateTex[id.xy] = float4(0, 0, same, 0); return; }
    const float l = luma(c);
    const float contrast = max(max(abs(l - luma(at(p + int2(1, 0)))), abs(l - luma(at(p - int2(1, 0))))),
                               max(abs(l - luma(at(p + int2(0, 1)))), abs(l - luma(at(p - int2(0, 1))))));
    float2 s = stateTex[id.xy].xy;
    s.x = change < kStill ? s.x + (1 - s.x) * kRise : 0;
    s.y = change < kStill ? max(contrast, s.y * kFade) : contrast;
    // The inward probes see the world beyond wide minimaps. Isolated noise must not arm the lock.
    const int scale = height >= 1800u ? 2 : 1;
    bool coherentNbrMove = false;
    uint moveHits = 0u;
    if (change < kStill) {
        const int r1 = 16 * scale;
        const int r2 = 36 * scale;
        const int inX = (p.x * 2 < int(width)) ? 1 : -1;
        const int inY = (p.y * 2 < int(height)) ? 1 : -1;
        const int wx = max(32 * scale, int(width) / 5);
        const int wy = max(24 * scale, int(height) / 5);
        const int2 offs[12] = {
            int2(r1, r1), int2(-r1, r1), int2(r1, -r1), int2(-r1, -r1),
            int2(inX * r2, 0), int2(0, inY * r2),
            int2(inX * wx, 0), int2(0, inY * wy),
            int2(inX * wx, inY * wy), int2(inX * (wx * 3 / 2), inY * wy),
            int2(inX * wx, inY * (wy * 3 / 2)), int2(inX * (wx * 2), inY * (wy * 2))
        };
        // HDR10 PQ compresses midtone scenery (gravel/concrete/foliage) into a narrower code range
        // than sRGB, so use a slightly lower probe threshold in PQ while staying well above static noise.
        const float probeThr = (outputMode == 2u) ? 0.028 : 0.035;
        uint validProbes = 0u;
        uint worldHits = 0u;
        [unroll] for (int i = 0; i < 12; ++i) {
            const int2 q = p + offs[i];
            if (q.x < 0 || q.y < 0 || q.x >= int(width) || q.y >= int(height)) continue;
            ++validProbes;
            const float3 nd = abs(perceptual(currentTex[q].rgb) - perceptual(previousTex[q].rgb));
            if (max(nd.r, max(nd.g, nd.b)) >= probeThr) {
                ++moveHits;
                if (i >= 6) ++worldHits;
            }
        }
        coherentNbrMove = (validProbes >= 4u) && (moveHits >= 3u) && (worldHits >= 1u);
    }
    const float previousProof = stateTex[id.xy].w;
    const float proof = change >= kStill ? 0.0 :
        coherentNbrMove ? lerp(previousProof, 1.0, 0.25) : previousProof * (moveHits ? 0.96 : 0.80);
    stateTex[id.xy] = float4(s, same, proof);
}
