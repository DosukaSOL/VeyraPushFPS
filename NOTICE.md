# VeyraPushFPS notice

VeyraPushFPS: frame generation, AI picture enhancement and streaming for consoles, videos and PC games.
Copyright (C) 2026 DosukaSOL, Likely7 and the VeyraPushFPS contributors.

VeyraPushFPS joins two GPL-3.0 projects by their own authors, with PushFPS Native built in:

- **Veyra** (https://github.com/Likely7/Veyra-NRVideo), Copyright (C) Likely7 and the Veyra contributors: the
  engine (capture, decoding, the processing graph, frame generation and enhancement backends, presentation,
  recording, streaming sources).
- **PushFPS** (https://github.com/DosukaSOL/PushFPS), Copyright (C) DosukaSOL and the PushFPS contributors, itself a
  modified version of Veyra: quick setup and profiles, PushFlow, Crosshair and Subtitle Hold, the HUD tools, the
  comparison clips, streaming mode, the redesign and the rest listed in its own notice.
- **PushFPS Native** (https://github.com/DosukaSOL/PushFPS-Native), Copyright (C) DosukaSOL: the PC-game edition,
  shipped unchanged in `native\` from its own release (packaging/native.json).

## Modifications (GPL-3.0 section 5a)

VeyraPushFPS started on **2026-12-06** from PushFPS 4.7.1 (commit `ec80c12e`) with its full history and Veyra's
under it. The changes since then, in short: the product's name, logo, icon and links; its own virtual camera
identity; PushFPS Native and ANR built in; NVIDIA's Video Effects runtime installed from NVIDIA's own download;
the Steam build and its depot policy (`packaging/steam/`); no update check (Steam updates the program). The
complete, dated list is the Git history of https://github.com/DosukaSOL/VeyraPushFPS.

## License

VeyraPushFPS is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
License version 3 as published by the Free Software Foundation (see [LICENSE](LICENSE)).

VeyraPushFPS is distributed in the hope that it will be useful, but **WITHOUT ANY WARRANTY**; without even the
implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
more details.

**Sold on Steam, open here.** The GPL allows selling copies. VeyraPushFPS's ready-made, signed program and its
updates are sold on Steam; every line of its source is here under the GPL-3.0, and anyone who receives the program
keeps every right the GPL gives. The names and logos are not part of that licence: see [TRADEMARKS.md](TRADEMARKS.md).
The Steam build does not use the Steamworks SDK and has no DRM.

VeyraPushFPS builds include Veyra's streaming sources:

- **PS5 Remote Play** compiles [chiaki-ng](https://github.com/streetpea/chiaki-ng) at the commit pinned in
  `.github/workflows/build-windows.yml` with the patches in `scripts/remoteplay/patches`. That part is also under the
  AGPL-3.0 with the upstream OpenSSL exception; see [licenses/remoteplay](licenses/remoteplay).
- **PC streaming** compiles [moonlight-common-c](https://github.com/moonlight-stream/moonlight-common-c) (GPL-3.0)
  with its pinned ENet and nanors (MIT).
- **Xbox streaming** links [libdatachannel](https://github.com/paullouisageneau/libdatachannel) (MPL-2.0) and its
  dependencies, built by vcpkg with the libjuice overlay (`scripts/xbox/vcpkg-overlay`).

The exact sources and recipes of these libraries ship with every Steam build in its `source` folder.

## Additional permission under GNU GPL version 3 section 7

Each copyright holder who has signed below gives this permission for the parts of VeyraPushFPS they hold the
copyright to (for DosukaSOL: everything written for PushFPS and for VeyraPushFPS; for Likely7: everything written for
Veyra and for VeyraPushFPS):

> If you modify VeyraPushFPS, or any covered work, by linking or combining it with any of the following, containing
> parts covered by the terms of their own licenses: the NVIDIA RTX SDKs (DLSS SDK and NGX SDK), the NVIDIA RTX Video
> SDK, the NVIDIA Video Effects and Video Frame Generation SDKs, the NVIDIA Optical Flow SDK, the NVIDIA CUDA driver API
> headers and runtime, the Intel XeSS SDK, the AMD FidelityFX SDK, the AMD AMF runtime, Microsoft DirectML, Apex
> Neural Rendering (ANR) by Apex Compute, or the unmodified runtime libraries and models these provide (together,
> "the SDKs"), the licensors of VeyraPushFPS grant you additional permission to convey the resulting work.
> Corresponding Source for a non-source form of such a combination does not need to include the source code of the
> parts of the SDKs used, but shall include the source code of VeyraPushFPS. The SDKs remain under their own
> licenses, and nothing here places them under the GPL.

Signed:

- **DosukaSOL**, 6 December 2026 (in the commit that added this text).
- **Likely7**: to sign, add your name and the date on this line in a commit of your own.

The third-party copyleft code above (chiaki-ng, moonlight-common-c) is not covered by this permission: it does not
link with the SDKs, and its own licences apply to it unchanged.

## NVIDIA SDK attribution

VeyraPushFPS.exe incorporates the NVIDIA DLSS SDK and NGX SDK under the NVIDIA RTX SDKs License, whose text is in
`licenses/sdk`. NVIDIA, NVIDIA RTX and DLSS are trademarks of NVIDIA Corporation. VeyraPushFPS is not sponsored or
endorsed by NVIDIA, AMD, Intel or Apex Compute. The app shows this attribution under *Settings, About*.

VeyraPushFPS also includes the shader source of the NVIDIA Image Scaling SDK 1.0.3 (Copyright (c) 2022 NVIDIA
CORPORATION & AFFILIATES) under the MIT License, in `third_party/nis`; the licence text is
`licenses/NVIDIA_Image_Scaling_SDK_MIT.txt`.

## What the Steam build contains and what it leaves out

`packaging/steam/depot-policy.json` decides it, file by file, and every build records the result in
`depot-manifest.json` (docs/STEAM.md explains each rule):

- NVIDIA files only as NVIDIA ships them (a valid NVIDIA signature) and only where a licence that allows passing
  them on is named: the DLSS runtimes under the NVIDIA RTX SDKs License, the CUDA runtime under the CUDA EULA.
- Never: community-modified NVIDIA files, community kernels without a licence, NVIDIA's model on non-NVIDIA cards.
- NVIDIA's Video Effects runtime (NVIDIA frame generation and VideoSuperRes) is not in the build. The user
  downloads NVIDIA's own package and *Settings → Components and licences* installs the NVIDIA-signed files from it.
- ANR by Apex Compute is included with Apex Compute's approval (packaging/anr.json), credited as text only. ANR is
  Apex Compute's own closed software, not open source and not covered by VeyraPushFPS's licence: its source and its
  files are not in this repository and this project does not publish them. Only VeyraPushFPS's code that loads it
  is here (`src/ngx/AnrProvider.cpp`).

## Source code

The Corresponding Source of every Steam build is the commit of this repository that its `source\SOURCE.txt` names.
The build recipe (exact dependency versions and commands) is `.github/workflows/build-windows.yml` in that commit.

## Third-party components

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and the [licenses](licenses) folder. Vendor SDKs (NVIDIA DLSS,
Intel XeSS, AMD FidelityFX) are downloaded at build time from their publishers under their own licenses and are not
part of this repository.
