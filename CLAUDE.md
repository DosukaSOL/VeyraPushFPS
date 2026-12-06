# VeyraPushFPS: notes for Claude and other agents

VeyraPushFPS is one app: frame generation, AI picture enhancement and streaming for consoles (capture card, PS5 Remote
Play, Xbox, Moonlight), videos and PC games (Native mode, PushFPS Native built in). It is made together by **Likely7**
and **DosukaSOL**, who both work in this repository. It is sold and updated on Steam; the code is public under the
GPL-3.0. Repository: https://github.com/DosukaSOL/VeyraPushFPS. Website: https://dosukasol.github.io/VeyraPushFPS/
(`website/`, published by `.github/workflows/pages.yml`).

The feature-by-feature engineering record (where each feature lives, what was measured, what failed and must not be
tried again, what is unverified) is [docs/ENGINEERING-RECORD.md](docs/ENGINEERING-RECORD.md). Read the row of a
feature before changing it. `AGENTS.md` is the engine's older work log (Chinese); read it for history.

## Rules

1. **VeyraPushFPS first.** Everything a user, Windows or another program can see says VeyraPushFPS: texts, images,
   device names, files a user finds. The repository, the README, the website and the app are about VeyraPushFPS as one
   app, never about two apps side by side. Veyra and PushFPS appear only as credits and related projects, **equally
   and in the same order (Veyra first, as in the name)**, and so do their makers (Likely7, DosukaSOL): the same size,
   the same number of links, no one more prominent (the owner's instruction, 6 December 2026). Every image in the app
   is VeyraPushFPS's (`assets/brand`, `scripts/brand/make_veyrapushfps_brand.py`, `scripts/brand/make_sunset.py`).
   Internal identifiers keep the engine's names (`veyra::`, `qml/Veyra`, `VEYRA_*`, CMake targets, data folders), so
   work from either maker keeps merging. Product name and links live in `include/veyra/Brand.h`.
2. **Ask which project.** DosukaSOL works on three projects in the same chats (VeyraPushFPS, PushFPS, PushFPS Native).
   When a request does not say which one, ask before changing anything.
3. **No downloads on GitHub.** No releases with program files, and no build artifacts once the repository is public
   (anyone signed in can download a public repository's artifacts): `build-windows.yml` uploads the package only while
   the repository is private, for 3 days. Steam is the only place the program comes from.
4. **The Steam depot holds only what may be passed on** (`packaging/steam/depot-policy.json`, `make_depot.py`,
   [docs/STEAM.md](docs/STEAM.md)). The default is to leave a file out. An NVIDIA file goes in only with a valid NVIDIA
   signature and a licence named in the policy; widening the policy needs that licence's name and a reason in the
   commit. Never: community-modified NVIDIA files, community kernels, NVIDIA's model on non-NVIDIA cards. NVIDIA's
   Video Effects runtime (VFG, VideoSuperRes) is installed by the user from NVIDIA's own download
   (`pushInstallNvidiaVfx`, Settings → Components). No Steamworks SDK and no DRM in the code.
5. **ANR ships with Apex Compute's approval** (`packaging/anr.json`, pinned by SHA-256), but it is **not open
   source**: never commit, publish or attach ANR's files or code (the repository, a release, a public artifact, the
   depot's `source` folder, a website or a video all leave them out) until Apex Compute open-sources it themselves.
   Using it and naming them is fine. Credit as text only, never their logo (their request). Only ANR's own folder is
   taken from their package, at build time.
6. **PushFPS Native is built in** (`native\`, `packaging/native.json`, `brand::kNativeVersion`: change both together).
   Every text that explains installing it says: single-player games without anti-cheat only, and why (anti-cheat cannot
   tell it from a cheat; accounts get banned).
7. **Translations** are keyed by the Simplified Chinese source string (`i18n/catalog.json`, 14 more languages). After
   changing or adding a string run `python3 -B scripts/i18n/extract.py`, fill every language of the new entries
   (`zh-TW`, `en`, `ja`, `ko` by hand; the other ten too), then `extract.py --check` must report 0 missing and 0
   placeholder problems.
8. **Be honest about verification.** Say what was built, run and tested, and on which hardware, in commit messages and
   to the makers. What users read (README, website, store page, app texts) never says something was not tested and
   never suggests it was when it was not; a limit a user must know is said as a limit.
9. **Licence.** Everything stays GPL-3.0 (the PS5 Remote Play part also AGPL-3.0). The section 7 permission for the
   SDKs in `NOTICE.md` is given by each maker who signed it there. Copy code from elsewhere only with a compatible
   licence and record it in `THIRD_PARTY_NOTICES.md`. The names and logos: `TRADEMARKS.md`.
10. **Never commit** SDKs, vendor runtimes or models, build output, user data, secrets or a private address. DosukaSOL's
    commits: `git -c user.name=DosukaSOL -c user.email=DosukaSOL@users.noreply.github.com commit`. Likely7 commits with
    his own identity.

## VeyraPushFPS's own parts

| What | Where |
|---|---|
| Product name, links, the two makers (`kVeyraMaker*`, `kPushFpsMaker*`), update check off (`kUpdateChecks`), ANR and Native bundled, Discord application id (empty until VeyraPushFPS has its own; the Discord status row is hidden until then) | `include/veyra/Brand.h` |
| About: the joint app's row, the Veyra and PushFPS rows (keep them the same size), both communities' Discord servers | `qml/Veyra/SettingsPage.qml` (`about-*`), link keys in `PushFps.cpp` `pushLinkUrl` |
| The Steam build: depot policy and maker, upload with steamcmd (only with `steam_branch` and the Steam secrets, never the default branch), the "Steam depot" step that starts the program from the depot | `packaging/steam/`, `.github/workflows/build-windows.yml`, test `tests/steam/test_make_depot.py` (checks workflow) |
| NVIDIA Video Effects from NVIDIA's download: only NVIDIA-signed DLLs into `runtime\experimental\vfg`; an RTX card without them is told where to get them | `pushInstallNvidiaVfx` / `pushNvidiaVfxState` (`src/ui/bridge/PushFps.cpp`), rows `set-nvidia-vfx*` in `SettingsPage.qml`, `Hardware.cpp` (vfg / sr16-23 reasons), `brand::kNvidiaVfx*` |
| PushFPS Native built in: Settings shows it as included (no download or remove) | `PushNativeMode::bundled`, rows `set-native*` |
| ANR built in | `packaging/anr.json`, `make_depot.py`, rows `set-anr*` |
| Its own virtual camera (CLSID `{378EEF90-886E-45E2-9C2C-176246A4F89B}`, "VeyraPushFPS Virtual Camera", `Local\VeyraPushFPSVirtualCamera...`, `veyrapushfps-virtualcam64/32.dll`, `veyrapushfps-camera-setup.exe`, `Program Files\VeyraPushFPSVirtualCamera`): never change it, never touch another program's | `src/virtualcam/virtualcam-guid.h`, `CameraSetup.cpp`, `src/engine/VirtualCamera.cpp`, `third_party/obs_virtualcam` |
| Brand files (icon, mark, stacked and horizontal logo; near-black `#0D0D0F`, white, lime `#A3F03A`) and everything made from them | `assets/brand/`, `scripts/brand/make_veyrapushfps_brand.py`, `scripts/brand/make_sunset.py`; the wordmark `qml/Veyra/PushWordmark.qml` ("Veyra PushFPS"), the lime in `Theme.qml` |
| Website (Inter Tight and Silkscreen, OFL, self-hosted; the frame stream canvas in `app.js`) | `website/` |
| Licence notice, name policy, privacy | `NOTICE.md`, `TRADEMARKS.md`, `PRIVACY.md` |

## Building and running CI

- While the repository is private, `build-windows.yml` runs only when started by hand (Windows minutes count double on
  private repositories); once it is public, pushes and pull requests build too. A full build takes about an hour.
  `gh workflow run build-windows.yml -R DosukaSOL/VeyraPushFPS --ref main` (add `-f release_tag=vX.Y.Z` for a version
  and `-f steam_branch=beta` to upload to Steam).
- The `checks` workflow (translations, protected features, the depot policy test, QML syntax) runs on every push.
- `screenshots.yml` photographs the real app from a build (`-f run_id=<build-windows run>`); the README and the website
  use those pictures. Never use another app's screenshots.
- Names the Windows headers take away (`small`, `far`, `near`) and Qt's keyword macros (`slots`, `signals`, `emit`,
  `foreach`, `forever`) are never variable names, even in pure headers; a list from C++ is not an Array in QML (use
  `Array.from`). More lessons: the end of docs/ENGINEERING-RECORD.md.

## Open before the first Steam upload

See the checklist at the end of [docs/STEAM.md](docs/STEAM.md): Likely7's signature on the section 7 permission, the
RTX Video SDK licence check, the startup music, Apex Compute's written approval kept on record, VeyraPushFPS's own
Discord application, code signing, the store page.

From Veyra's newer releases, brought in one feature at a time (each its own commit, "From Veyra: ..."): starting with
Windows, the automatic Windows HDR switch, HLG auto-detection and keyboard access to the home page's source cards.
Not yet in this code (each conflicts in core files and needs a build to bring in): native Y210/P210 capture, Lanczos-2
scaling, the RTX VSR strength slider (it needs Veyra's earlier VSR strength and NIS work first), the BT.2390
screenshots, the Xbox WebView2 transport, PSN streaming over the internet, the GPU overload and border guards.
Likely7 knows these best.

The startup animation, the README's animated logo and the videos' logo intro are one timeline:
`scripts/brand/veyrapushfps_motion.py` (draws them) and `qml/Veyra/VeyraPushFpsIntro.qml` (the app's copy of its
numbers): change both together. The introduction video is `scripts/brand/make_veyrapushfps_video.py`.
