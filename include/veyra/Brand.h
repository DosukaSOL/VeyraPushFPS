#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL, Likely7 and the VeyraPushFPS contributors.
// VeyraPushFPS product identity: the one place that names the product and its homes.
//
// VeyraPushFPS is the joint edition of Veyra (https://github.com/Likely7/Veyra-NRVideo, by Likely7) and
// PushFPS (https://github.com/DosukaSOL/PushFPS, by DosukaSOL), with PushFPS Native built in. Internal
// identifiers (namespaces, target names, the qml/Veyra module, window classes, data folders) keep the
// engine's names on purpose so work from either project keeps merging; only what a user sees uses these.

namespace veyra::brand {
inline constexpr const char* kProductName = "VeyraPushFPS";
inline constexpr const wchar_t* kProductNameW = L"VeyraPushFPS";

// The repository holds the source (GPL-3.0). VeyraPushFPS is sold and updated through Steam only: there are no
// downloads on GitHub, so the in-app update check is off (kUpdateChecks) and the release constants below only
// keep the update code compiling. Steam updates the program; nothing in it asks GitHub for a newer version.
inline constexpr bool kUpdateChecks = false;
inline constexpr const char* kRepositoryUrl = "https://github.com/DosukaSOL/VeyraPushFPS";
inline constexpr const char* kIssuesUrl = "https://github.com/DosukaSOL/VeyraPushFPS/issues";
inline constexpr const char* kReleasesUrl = "https://github.com/DosukaSOL/VeyraPushFPS";
inline constexpr const char* kLatestReleaseApi = "";
inline constexpr const char* kReleaseTagPathPrefix = "/DosukaSOL/VeyraPushFPS/releases/tag/";

// Signed updates (ui/UpdateVerify.h): the public half of the key that signs each release's
// SHA256SUMS.txt in CI (repository secret UPDATE_SIGNING_KEY, scripts/release/publish.sh), RSA-3072,
// set by the owner on 2026-11-17. A release without a valid signature only opens its page.
inline constexpr const char* kUpdatePublicKeyPem =
    "-----BEGIN PUBLIC KEY-----\n"
    "MIIBojANBgkqhkiG9w0BAQEFAAOCAY8AMIIBigKCAYEAzde5/JxCb5Lmm9Vn1AO8\n"
    "+p1catx28QV1oxczwjP/5U7bqEQRMcn2rkQSnaGCoRb8c8WPaKpuB3kxb1iftzxL\n"
    "c4KXQXhlMaaZhQJdqA4UAxv2Jn9Kt1+Fcr/9xmpX/ysAvzcX5rJp76sMOXxN6824\n"
    "x/O+6sEzFQg+6/hBzYrh107owbtSYMOlL41NwK2JlhS8BFVzNW+mpL2eqaZfdSdW\n"
    "+ScEIjvuV0h/4sfsVKFh+TgF1pJ+ScaoPEMub9K51zz9oTXoPk0SyF5+8tBcDf/w\n"
    "fNvIYmHT3El93rNiBtrSlhMBbtVPoum+ozwy3i8hTKqqNwnueTQT0ckrfTuaK31E\n"
    "FvbffEOn6NMixTLACR3fUKGLURCYUp6IOgc7SOe9zU8cWz9S3fIcgQJS/zGvJwaZ\n"
    "V0WtBCCQBFj3+x1AUIid2/BQxFrHivoKlreiQ45eLHSuHnS3P7h17oEz3gEjW9jZ\n"
    "dcO8aD0TnNU2tDY1OUYPWvFr8yn0iDsEEXmh0Zb98blNAgMBAAE=\n"
    "-----END PUBLIC KEY-----\n";
inline constexpr const char* kReleaseDownloadPathPrefix = "/DosukaSOL/VeyraPushFPS/releases/download/";

// The two projects VeyraPushFPS joins, credited equally in About, the README, the website and the store page.
inline constexpr const char* kUpstreamName = "Veyra";
inline constexpr const char* kUpstreamUrl = "https://github.com/Likely7/Veyra-NRVideo";
inline constexpr const char* kVeyraMaker = "Likely7";
inline constexpr const char* kPushFpsName = "PushFPS";
inline constexpr const char* kPushFpsUrl = "https://github.com/DosukaSOL/PushFPS";
inline constexpr const char* kPushFpsWebsiteUrl = "https://dosukasol.github.io/PushFPS/";

// ANR (Apex Neural Rendering) frame generation by Apex Compute. VeyraPushFPS ships ANR's runtime in
// runtime\experimental\anr with Apex Compute's approval (the owner's word, December 2026; packaging/anr.json pins the
// release and its hashes). Credited as text only: Apex Compute asked that their logo is not used. False would
// hide it from every menu and report it unavailable.
inline constexpr bool kAnrFrameGeneration = true;
inline constexpr bool kAnrBundled = true;
inline constexpr const char* kAnrName = "Apex Neural Rendering (ANR)";
inline constexpr const char* kAnrMaker = "Apex Compute";
inline constexpr const char* kAnrUrl = "https://github.com/apex-compute/ANR";
inline constexpr const char* kAnrReleasesUrl = "https://github.com/apex-compute/ANR/releases";
// NVIDIA Video Effects (NVIDIA's frame generation, VFG, and VideoSuperRes): NVIDIA's own runtime, from NVIDIA's
// official nvidia-vfx package on PyPI. Its terms do not let VeyraPushFPS pass it on, so it is not in the Steam
// depot: the user downloads NVIDIA's file and Settings -> Components installs the NVIDIA-signed DLLs from it
// into runtime\experimental\vfg (pushInstallNvidiaVfx). kNvidiaVfxWheelSha256 is the file the engine was
// built and tested against (THIRD_PARTY_NOTICES.md); another version is still taken when every DLL in it
// carries NVIDIA's valid signature.
inline constexpr const char* kNvidiaVfxPageUrl = "https://pypi.org/project/nvidia-vfx/0.2.0.0/#files";
inline constexpr const char* kNvidiaVfxWheel = "nvidia_vfx-0.2.0.0-cp311-cp311-win_amd64.whl";
inline constexpr const char* kNvidiaVfxWheelSha256 = "5aaf6a42bc6b6dbbf52fcb714194c994a6893cbbf7ada38bc2165a1f83e4a6fc";
// PushFlow (PushFPS's own frame generation) runs RIFE (MIT, hzwer); credited in About.
inline constexpr const char* kRifeUrl = "https://github.com/hzwer/Practical-RIFE";
inline constexpr const char* kApexUrl = "https://apexcompute.com";
// VeyraPushFPS is a collaboration of Veyra (Likely7) and PushFPS (DosukaSOL): the two are credited equally and in
// the same order everywhere (Veyra first, as in the name), in About, the README and the website.
inline constexpr const char* kVeyraMakerName = "Likely7";
inline constexpr const char* kVeyraMakerUrl = "https://github.com/Likely7";
inline constexpr const char* kPushFpsMakerName = "DosukaSOL";
inline constexpr const char* kPushFpsMakerUrl = "https://x.com/DosukaSOL";
inline constexpr const char* kCreatorName = kPushFpsMakerName;   // older name, kept for the link key "creator"
inline constexpr const char* kCreatorUrl = kPushFpsMakerUrl;
inline constexpr const char* kCoCreatorName = kVeyraMakerName;
inline constexpr const char* kCoCreatorUrl = kVeyraMakerUrl;
// Each project's own community; About shows both.
inline constexpr const char* kVeyraDiscordUrl = "https://discord.gg/qetVZTRkC";
inline constexpr const char* kDiscordUrl = "https://discord.gg/N88znNpSgC";   // PushFPS's
// VeyraPushFPS's website (the button of the Discord status points to it).
inline constexpr const char* kWebsiteUrl = "https://dosukasol.github.io/VeyraPushFPS/";
// PushFPS Native: built into VeyraPushFPS (<program folder>\native), always there. kNativeVersion is the release
// the build takes from PushFPS Native's GitHub release, pinned by SHA-256 (packaging/native.json): change both together.
inline constexpr bool kNativeBundled = true;
inline constexpr const char* kNativeName = "PushFPS Native";
inline constexpr const char* kNativeVersion = "1.0.1";
inline constexpr const char* kNativeRepositoryUrl = "https://github.com/DosukaSOL/PushFPS-Native";
inline constexpr const char* kNativeWebsiteUrl = "https://dosukasol.github.io/PushFPS-Native/";
// Discord status (ui/PushDiscordPresence.h): VeyraPushFPS needs its own application in Discord's developer portal
// (Discord shows the application's name after "Playing"). Empty = the Discord status row is not offered. The owner
// fills this in once the application exists; its id is public, there is no secret for it.
inline constexpr const char* kDiscordApplicationId = "";
}
