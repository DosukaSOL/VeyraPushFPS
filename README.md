<div align="center">

<img src="assets/veyrapushfps-banner.png" alt="Veyra PushFPS" width="560">

### Frame generation, AI picture enhancement and streaming, for consoles, videos and PC games.

VeyraPushFPS is the joint edition of **[Veyra](https://github.com/Likely7/Veyra-NRVideo)** by Likely7 and
**[PushFPS](https://github.com/DosukaSOL/PushFPS)** by DosukaSOL, with **[PushFPS Native](https://github.com/DosukaSOL/PushFPS-Native)**
built in. One program, both makers, everything from both projects.

[![Coming soon to Steam](https://img.shields.io/badge/Steam-coming%20soon-A3F03A?style=for-the-badge&logo=steam&logoColor=0D0D0F&labelColor=A3F03A)](#coming-to-steam)
&nbsp;
[![Website](https://img.shields.io/badge/Website-VeyraPushFPS-1b1b20?style=for-the-badge)](https://dosukasol.github.io/VeyraPushFPS/)
&nbsp;
[![Discord](https://img.shields.io/badge/Discord-join%20us-1b1b20?style=for-the-badge&logo=discord&logoColor=white)](https://discord.gg/N88znNpSgC)

[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-A3F03A?style=flat-square)](LICENSE)
[![Veyra](https://img.shields.io/badge/engine-Veyra%20by%20Likely7-1b1b20?style=flat-square)](https://github.com/Likely7/Veyra-NRVideo)
[![PushFPS](https://img.shields.io/badge/from-PushFPS%20by%20DosukaSOL-1b1b20?style=flat-square)](https://github.com/DosukaSOL/PushFPS)
[![PushFPS Native](https://img.shields.io/badge/built%20in-PushFPS%20Native-1b1b20?style=flat-square)](https://github.com/DosukaSOL/PushFPS-Native)

<br>

<img src="assets/screenshots/home.png" alt="VeyraPushFPS home screen: sources on the left, the picture in the middle, quick setup on the right" width="860">

</div>

---

## What it does

- **Consoles at 60, 120 or more FPS.** Play a 30 FPS console game through a capture card, PS5 Remote Play, Xbox streaming
  or Moonlight, and VeyraPushFPS adds generated frames in real time on your PC. Nothing changes on the console.
- **PC games with Native mode.** PushFPS Native adds frame generation, Native HDR, sharpening and a live in-game menu to
  single-player Direct3D 11 and 12 games, set up from the Native page in the sidebar.
- **Videos and streams.** Files, network streams and screen capture get the same frame generation, AI picture
  enhancement, upscaling and HDR as the console picture.
- **One place for every method.** NVIDIA's frame generation, FSR, XeSS, ANR by Apex Compute and PushFlow (its own,
  for every DirectX 12 card), chosen per game, with a one-click test that picks the best for your PC.

## Only in VeyraPushFPS

<table>
<tr>
<td width="33%" valign="top">

**PushFPS Native built in**<br>
The Native page is always there: pick a single-player PC game, install Native into it, change its settings. Steam
games are checked against Steam's own record first.

</td>
<td width="33%" valign="top">

**ANR included**<br>
Apex Neural Rendering frame generation comes with the program, with Apex Compute's approval. No separate download.

</td>
<td width="33%" valign="top">

**Both engines' work in one**<br>
Veyra's engine with PushFPS's quick setup, PushFlow, Crosshair Hold, Subtitle Hold, comparison clips and streaming
mode, from the two people who wrote them.

</td>
</tr>
<tr>
<td valign="top">

**On Steam**<br>
One install with the runtimes that may ship, automatic updates through Steam, nothing to configure first.

</td>
<td valign="top">

**NVIDIA's own runtime in one step**<br>
NVIDIA's frame generation and video super resolution install from NVIDIA's official download inside the app; only
files with NVIDIA's signature are taken.

</td>
<td valign="top">

**Beside your other tools**<br>
Its own virtual camera, its own folder and settings: VeyraPushFPS installs next to PushFPS, Veyra and OBS without
touching theirs.

</td>
</tr>
</table>

## Coming to Steam

VeyraPushFPS is coming to Steam soon. The Steam build is the ready-made program with its runtimes, kept up to date by
Steam. The complete source code is here, under the GPL-3.0.

## The family

| | What it is | |
|---|---|---|
| **Veyra** | Likely7's real-time video engine: AI picture enhancement, super resolution, HDR and frame generation for videos, streams and capture cards. | [github.com/Likely7/Veyra-NRVideo](https://github.com/Likely7/Veyra-NRVideo) |
| **PushFPS** | DosukaSOL's console frame generation app, built on Veyra: quick setup, PushFlow, the HUD tools, streaming mode. Free. | [github.com/DosukaSOL/PushFPS](https://github.com/DosukaSOL/PushFPS) · [website](https://dosukasol.github.io/PushFPS/) |
| **PushFPS Native** | Frame generation, Native HDR and an in-game menu inside single-player PC games. | [github.com/DosukaSOL/PushFPS-Native](https://github.com/DosukaSOL/PushFPS-Native) · [website](https://dosukasol.github.io/PushFPS-Native/) |
| **VeyraPushFPS** | All of it in one program, on Steam. | this repository · [website](https://dosukasol.github.io/VeyraPushFPS/) |

## Features

**Sources:** capture cards (DirectShow, with format and sound found automatically), PS5 Remote Play with voice chat,
Xbox streaming, Moonlight and Sunshine, video files, network streams, screen and window capture, the Frame Input API.

**Frame generation:** NVIDIA's frame generation methods, AMD FSR 3.1 and FSR 4, Intel XeSS, ANR by Apex Compute, AMD
FRC and PushFlow; 2X to 4X or a target frame rate; adaptive multiplier, Frame Pacing Repair, smooth frame pacing and
G-SYNC / FreeSync set-up.

**Picture:** AI picture enhancement with its own look and fine-tuning, upscaling (FSR, NVIDIA Image Scaling and more),
HDR output and SDR to HDR, Dolby Vision, crop and resize, ambient fill for wide screens.

**HUD:** Crosshair Hold and Subtitle Hold keep a crosshair and subtitles sharp while the world moves, HUD protection
boxes, automatic HUD detection, Live HUD Lock and game presets.

**Record and share:** recording with instant replay and clip markers, before/after comparison clips (split, side by
side, vertical, reveal), streaming mode with scenes and an audio mixer, going live to several platforms at once, a
virtual camera and an OBS Studio plugin.

**Control:** quick setup with console and game profiles, Optimise for my PC, Check my setup, latency readout and lip
sync, mouse and keyboard as a controller on PS5 and Xbox, controller remapping, local control for Stream Deck,
15 interface languages, a new design and the classic one.

Every one of these is explained in detail in the [PushFPS guide](https://github.com/DosukaSOL/PushFPS#readme), which
describes the same features.

## PC games: Native mode

<img src="assets/screenshots/native.png" alt="The Native page: a list of PC games, the chosen game's frame generation and HDR settings" width="760">

Native mode installs PushFPS Native beside a single-player Direct3D 11 or 12 game and lets you change its frame
generation, HDR, sharpening and frame limit there. Ctrl+Shift+N opens its menu in the game.

> **Single-player games without anti-cheat only.** Anti-cheat software cannot tell PushFPS Native from a cheat, and
> accounts get banned for it, some for good. Native mode refuses games with known anti-cheat, and for Steam games it
> reads Steam's own record first.

## What you need

- Windows 10 or 11, 64-bit, and a graphics card with DirectX 12.
- For consoles: a capture card, or PS5 Remote Play, Xbox streaming or Moonlight on your network.
- NVIDIA's methods need an NVIDIA RTX card; FSR, XeSS, ANR and PushFlow run on NVIDIA, AMD and Intel cards.

## Open source, sold on Steam

VeyraPushFPS is free software under the [GNU GPL-3.0](LICENSE) (the PS5 Remote Play part also AGPL-3.0). Steam sells the
ready-made, signed program and its updates; there are no downloads here. Anyone who receives the program keeps every
right the GPL gives, and the code is here to read, build and change. The names and logos are not part of that
licence: see [TRADEMARKS.md](TRADEMARKS.md). How the Steam build handles the vendors' SDKs is in
[docs/STEAM.md](docs/STEAM.md); the licence notice and the SDK permission are in [NOTICE.md](NOTICE.md).

**Privacy:** VeyraPushFPS sends nothing about you anywhere. It has no telemetry and no update check (Steam updates it).
Features that use the network do it only when you use them: streaming sources, going live, Discord sharing and online
translation. Details: [PRIVACY.md](PRIVACY.md).

## Build from source

Visual Studio 2022 with the C++ workload, CMake 3.24 or newer and Qt 6.8.3 (the version Veyra's runtime package uses):

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=<Qt 6.8 msvc2022_64>
cmake --build build --config Release --target veyra_qml_ui
```

The complete recipe, with every pinned dependency (FFmpeg, the vendors' SDKs, the streaming libraries), is
[.github/workflows/build-windows.yml](.github/workflows/build-windows.yml); it also runs every test. The program runs on
Veyra's runtime package (Qt, FFmpeg and the vendors' runtimes); `packaging/Install-PushFPS.ps1` puts a build together
with it, and `packaging/steam/make_depot.py` makes the Steam depot.

## Credits

- **Likely7**: Veyra, the engine VeyraPushFPS is built on.
- **DosukaSOL**: PushFPS and PushFPS Native.
- **Apex Compute**: [ANR frame generation](https://github.com/apex-compute/ANR).
- **hzwer**: [RIFE](https://github.com/hzwer/Practical-RIFE), the network PushFlow runs.
- NVIDIA Image Scaling (MIT), AMD FidelityFX, Intel XeSS, [chiaki-ng](https://github.com/streetpea/chiaki-ng),
  [moonlight-common-c](https://github.com/moonlight-stream/moonlight-common-c), Qt, FFmpeg and everyone listed in
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- Everyone who contributed code, translations and reports to Veyra and PushFPS.

NVIDIA, DLSS and RTX are trademarks of NVIDIA Corporation; AMD and FidelityFX of Advanced Micro Devices; Intel and
XeSS of Intel; Steam of Valve. VeyraPushFPS is not sponsored or endorsed by any of them.
