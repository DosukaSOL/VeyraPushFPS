<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/veyrapushfps-logo-animated-dark.png">
  <img src="assets/veyrapushfps-logo-animated-light.png" alt="Veyra PushFPS" width="640">
</picture>

### Frame generation, AI picture enhancement and streaming, for consoles, videos and PC games.

One app, made together by **Likely7** and **DosukaSOL**: the best of Veyra and PushFPS in one place, with PC games built in.

[![Coming soon to Steam](https://img.shields.io/badge/Steam-coming%20soon-A3F03A?style=for-the-badge&logo=steam&logoColor=0D0D0F&labelColor=A3F03A)](#coming-to-steam)
&nbsp;
[![Website](https://img.shields.io/badge/Website-VeyraPushFPS-1b1b20?style=for-the-badge)](https://dosukasol.github.io/VeyraPushFPS/)
&nbsp;
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-1b1b20?style=for-the-badge)](LICENSE)

</div>

---

## What it does

- **Consoles at 60, 120 or more FPS.** Play a 30 FPS console game through a capture card, PS5 Remote Play, Xbox streaming
  or Moonlight, and VeyraPushFPS adds generated frames in real time on your PC. Nothing changes on the console.
- **PC games, smoother.** Native mode adds frame generation, Native HDR, sharpening and a live in-game menu to
  single-player Direct3D 11 and 12 games.
- **Videos and streams.** Files, network streams and screen capture get the same frame generation, AI picture
  enhancement, upscaling and HDR.
- **Every method in one place.** NVIDIA's frame generation, FSR, XeSS, ANR and PushFlow, chosen per game, with a
  one-click test that picks the best one for your PC.

## Highlights

<table>
<tr>
<td width="33%" valign="top">

**Consoles and PC games**<br>
A capture card, PS5, Xbox or Moonlight on one side, single-player PC games on the Native page: one app for both.

</td>
<td width="33%" valign="top">

**ANR included**<br>
Apex Neural Rendering frame generation by Apex Compute comes with the app, next to every other method.

</td>
<td width="33%" valign="top">

**A HUD that stays sharp**<br>
Crosshair Hold and Subtitle Hold keep the crosshair and subtitles still while the world moves.

</td>
</tr>
<tr>
<td valign="top">

**AI picture enhancement and HDR**<br>
Sharper, cleaner pictures with their own look, upscaling to your screen, SDR to HDR and Dolby Vision.

</td>
<td valign="top">

**Record and go live**<br>
Recording, instant replay, before/after comparison clips, streaming mode with scenes, and a virtual camera.

</td>
<td valign="top">

**On Steam**<br>
One install with everything that may ship, and automatic updates through Steam.

</td>
</tr>
</table>

## A look inside

<table>
<tr>
<td width="50%"><img src="assets/screenshots/home.png" alt="The home page: sources, the picture and quick setup"></td>
<td width="50%"><img src="assets/screenshots/native.png" alt="Native mode for single-player PC games"></td>
</tr>
<tr>
<td align="center"><sub>Home: every source, the picture and quick setup in one window</sub></td>
<td align="center"><sub>Native mode: single-player PC games, with its safety rules first</sub></td>
</tr>
<tr>
<td><img src="assets/screenshots/frame-generation.png" alt="Professional mode, frame generation"></td>
<td><img src="assets/screenshots/live.png" alt="Streaming mode with scenes and the audio mixer"></td>
</tr>
<tr>
<td align="center"><sub>Professional mode: every setting, a click away</sub></td>
<td align="center"><sub>Streaming mode: scenes, the mixer, going live and recording</sub></td>
</tr>
</table>

## Coming to Steam

VeyraPushFPS is coming to Steam soon. The Steam build is the ready-made app with its runtimes, kept up to date by
Steam. The complete source code is here, under the GPL-3.0.

## Features

**Sources:** capture cards (format and sound found automatically), PS5 Remote Play with voice chat, Xbox streaming,
Moonlight and Sunshine, video files, network streams, screen and window capture, the Frame Input API.

**Frame generation:** NVIDIA's frame generation methods, AMD FSR 3.1 and FSR 4, Intel XeSS, ANR, AMD FRC and PushFlow,
which runs on every DirectX 12 card; 2X to 4X or a target frame rate, adaptive multiplier, Frame Pacing Repair, smooth
frame pacing and G-SYNC / FreeSync set-up.

**Picture:** AI picture enhancement with its own look and fine-tuning, upscaling (FSR, NVIDIA Image Scaling and more),
HDR output and SDR to HDR, Dolby Vision, crop and resize, ambient fill for wide screens.

**HUD:** Crosshair Hold, Subtitle Hold, HUD protection boxes, automatic HUD detection, Live HUD Lock and game presets.

**Record and share:** recording with instant replay and clip markers, before/after comparison clips (split, side by
side, vertical, reveal), streaming mode with scenes and an audio mixer, going live to several platforms at once, a
virtual camera and an OBS Studio plugin.

**Control:** quick setup with console and game profiles, Optimise for my PC, Check my setup, latency readout and lip
sync, mouse and keyboard as a controller on PS5 and Xbox, controller remapping, local control for Stream Deck,
15 interface languages, themes and accents.

## PC games: Native mode

The Native page installs PushFPS Native beside a single-player Direct3D 11 or 12 game and sets its frame generation,
HDR, sharpening and frame limit. Ctrl+Shift+N opens its menu in the game.

> **Single-player games without anti-cheat only.** Anti-cheat software cannot tell it from a cheat, and accounts get
> banned for it, some for good. Native mode refuses games with known anti-cheat, and for Steam games it reads Steam's
> own record first.

## What you need

- Windows 10 or 11, 64-bit, and a graphics card with DirectX 12.
- For consoles: a capture card, or PS5 Remote Play, Xbox streaming or Moonlight on your network.
- NVIDIA's methods need an NVIDIA RTX card; FSR, XeSS, ANR and PushFlow run on NVIDIA, AMD and Intel cards. NVIDIA's
  frame generation runtime installs in the app from NVIDIA's own download.

## Open source, sold on Steam

VeyraPushFPS is free software under the [GNU GPL-3.0](LICENSE) (the PS5 Remote Play part also AGPL-3.0). Steam sells the
ready-made, signed app and its updates; there are no downloads here. Anyone who receives the app keeps every right
the GPL gives, and the code is here to read, build and change. The name and logo are not part of that licence: see
[TRADEMARKS.md](TRADEMARKS.md). How the Steam build handles the vendors' SDKs is in [docs/STEAM.md](docs/STEAM.md); the
licence notice is [NOTICE.md](NOTICE.md).

**Privacy:** VeyraPushFPS sends nothing about you anywhere. It has no telemetry and no update check (Steam updates it).
Features that use the network do it only when you use them: streaming sources, going live, Discord sharing and online
translation. Details: [PRIVACY.md](PRIVACY.md).

## Build from source

Visual Studio 2022 with the C++ workload, CMake 3.24 or newer and Qt 6.8.3:

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=<Qt 6.8.3 msvc2022_64>
cmake --build build --config Release --target veyra_qml_ui
```

The complete recipe, with every pinned dependency (FFmpeg, the vendors' SDKs, the streaming libraries), is
[.github/workflows/build-windows.yml](.github/workflows/build-windows.yml); it also runs every test.
`packaging/steam/make_depot.py` makes the Steam depot.

## Credits

**VeyraPushFPS is made by Likely7 and DosukaSOL.**

- **Apex Compute**: [ANR frame generation](https://github.com/apex-compute/ANR).
- **hzwer**: [RIFE](https://github.com/hzwer/Practical-RIFE), the network PushFlow runs.
- NVIDIA Image Scaling (MIT), AMD FidelityFX, Intel XeSS, [chiaki-ng](https://github.com/streetpea/chiaki-ng),
  [moonlight-common-c](https://github.com/moonlight-stream/moonlight-common-c), Qt, FFmpeg and everyone listed in
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- Everyone who contributed code, translations and reports.

Related projects by the same makers: [Veyra](https://github.com/Likely7/Veyra-NRVideo) ·
[PushFPS](https://github.com/DosukaSOL/PushFPS) · [PushFPS Native](https://github.com/DosukaSOL/PushFPS-Native)

NVIDIA, DLSS and RTX are trademarks of NVIDIA Corporation; AMD and FidelityFX of Advanced Micro Devices; Intel and
XeSS of Intel; Steam of Valve. VeyraPushFPS is not sponsored or endorsed by any of them.
