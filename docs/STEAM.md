# VeyraPushFPS on Steam

How VeyraPushFPS is sold on Steam while its code stays open, and how it uses the vendors' SDKs without breaking
their terms. For both makers (DosukaSOL, Likely7) and anyone who builds it.

## The model: open code, paid build

- **All code is public under the GPL-3.0** (the PS5 Remote Play part also AGPL-3.0). The GPL allows selling copies.
- **Steam sells the ready-made program and its updates.** There are no downloads on GitHub: no releases, and once
  the repository is public no build artifacts (a public repository's artifacts can be downloaded by anyone signed in).
- **What the GPL means for buyers:** whoever receives the program may share and change it, and the source is here.
  That cannot be taken away by Steam's terms or ours, so a determined person can build it themselves or pass on a
  copy. What they cannot do is use the name or logo: [TRADEMARKS.md](../TRADEMARKS.md) (GPL-3.0 section 7(e)).
  What a buyer pays for is the signed, tested build, the bundled runtimes, automatic updates and support.
- **No Steamworks SDK and no DRM.** The Steamworks SDK's licence does not fit GPL code, and the program needs
  nothing from it: Steam installs, updates and launches it like any app. Achievements, overlays or cloud saves
  would need it and are not used.
- **No update check in the program** (`brand::kUpdateChecks = false`): Steam updates it. Settings live in the program
  folder (`runtime_local\user-data-2.0.0`), as in every Veyra build; uninstalling through Steam removes them too.

## What goes into the build

`packaging/steam/make_depot.py` builds the depot from the same pieces the developer installer uses, filtered by
`packaging/steam/depot-policy.json`. Every build makes it (the "Steam depot" step of `build-windows.yml`), checks
that the program starts from it, and lists every file it holds and every file it left out with the reason in
`depot-manifest.json`. `tests/steam/test_make_depot.py` checks the rules in the checks workflow.

| Part | In the Steam build? | Why |
|---|---|---|
| VeyraPushFPS itself, its QML, shaders, PushFlow (ONNX Runtime, DirectML, RIFE models) | Yes | GPL-3.0 / MIT, ours or redistributable |
| Qt, FFmpeg, dav1d, zlib, libdovi | Yes | LGPL / BSD / MIT; licences in `licenses\` |
| AMD FidelityFX runtimes (FSR upscaling, FSR frame generation, optical flow) | Yes | MIT |
| Intel XeSS runtimes | Yes | Intel's XeSS licence allows redistribution |
| NVIDIA DLSS Super Resolution, Frame Generation, Ray Reconstruction (`nvngx_dlss*.dll`) | Yes, only NVIDIA-signed originals | NVIDIA RTX SDKs License: the unmodified runtime may ship in an application with material additional functionality, with NVIDIA's attribution (shown in About and in NOTICE.md) |
| NVIDIA CUDA runtime (`cudart64_12.dll`) | Yes, signed | CUDA EULA, Attachment A lists cudart as redistributable |
| NVIDIA Video Effects runtime: NVIDIA frame generation (VFG) and VideoSuperRes | **No: the user installs NVIDIA's own download** | Its terms (NVIDIA Software License + AI product terms) do not clearly let us pass it on. *Settings → Components and licences → NVIDIA frame generation* opens NVIDIA's page on PyPI; the user downloads NVIDIA's `nvidia-vfx` package and picks it; only DLLs with a valid NVIDIA signature are copied into `runtime\experimental\vfg`. An RTX card without them is told where to get them. |
| NVIDIA RTX Video Super Resolution and RTX Video HDR (`nvngx_vsr.dll`, `nvngx_truehdr.dll`) | **Not yet** | The RTX Video SDK is meant for applications, but its licence text has not been checked here. A developer who has accepted the RTX Video SDK licence checks that it allows shipping these two files; if so, move their two lines from `deny_paths` to `nvidia_allowed` with the licence's name, in a commit that says so. |
| Community-modified NVIDIA files (the RTX 20–50 AI enhancement build, other dlssnr builds), community DLSS-G kernels | **Never** | Not NVIDIA originals / no licence granted |
| NVIDIA's model on AMD cards (`amd-nr*`) | **Never** | NVIDIA licenses those runtimes for NVIDIA graphics only |
| ANR (Apex Neural Rendering FG) by Apex Compute | Yes | Apex Compute's approval (the owner's word, December 2026). Keep their written approval with the project's records. Credit as text only, never their logo (their request). `packaging/anr.json` pins the release and its hashes; only ANR's own folder is taken, not OptiScaler or the installers. ANR is not open source: it goes into the depot's program files only, never into `source\`, the repository or any public artifact. |
| PushFPS Native (`native\`) | Yes | GPL-3.0, DosukaSOL's; `packaging/native.json` pins the release |
| Veyra's startup music | Not yet | Its notice limits it to Veyra's own packages. Likely7 decides whether VeyraPushFPS counts; then remove its line from `deny_paths`. |
| Source of the streaming libraries (`source\`) | Yes | The corresponding source the AGPL/GPL parts need, beside the program |

The rule behind the table: **the default is to leave a file out.** An NVIDIA file is kept only when it carries a
valid NVIDIA signature *and* the policy names the licence that lets it be passed on. Widening the policy needs that
licence's name and a reason in the commit.

### Why the SDKs and the GPL can live together

The GPL covers VeyraPushFPS's own code. NVIDIA's NGX licence says the SDK may not be made subject to an open-source
licence, and the GPL could be read to reach code that is linked with it. The section 7 additional permission in
[NOTICE.md](../NOTICE.md) settles that for the code both makers wrote: combining it with the listed SDKs is allowed,
and the SDKs stay under their own licences. **Likely7 signs it for Veyra's code by adding his line in NOTICE.md**;
until then it covers DosukaSOL's code (all of PushFPS and VeyraPushFPS). The third-party copyleft code (chiaki-ng,
moonlight-common-c) does not link with the SDKs.

This is the makers' reading of the licences, not legal advice. Before money changes hands it is worth having a
lawyer look at this page, NOTICE.md and the store copy once.

## Setting up the Steam side (owner)

1. Steamworks: pay the Steam Direct fee for the app, finish the paperwork, create the app (type: Software) and one
   Windows depot. Note the **App ID** and the **Depot ID**.
2. Make a separate Steam account for builds and give it only the rights to upload builds for this app.
3. On a PC, run Valve's steamcmd once and sign in with that account (Steam Guard asks for a code once):
   `steamcmd +login <build account> +quit`. Then take `steamcmd\config\config.vdf` and store it base64-encoded as the
   repository secret **STEAM_CONFIG_VDF** (PowerShell: `[Convert]::ToBase64String([IO.File]::ReadAllBytes("config.vdf"))`).
4. Repository settings: secret **STEAM_USERNAME** (the build account's name); variables **STEAM_APP_ID** and
   **STEAM_DEPOT_ID**.
5. Steamworks → the app → Installation → General: launch option `VeyraPushFPS.exe`, OS Windows 64-bit.
6. In Steamworks, create a branch `beta` (with a password while testing).

## Making a Steam build

```
gh workflow run build-windows.yml -R DosukaSOL/VeyraPushFPS --ref main -f release_tag=v1.0.0 -f steam_branch=beta
```

The build compiles, runs every test, makes the depot, starts the program from it, and uploads it to the `beta`
branch. Try it from Steam (Library → VeyraPushFPS → Properties → Betas). To release it, set the build live on the
`default` branch in Steamworks (Builds page); the workflow never does that itself.

Without `steam_branch` nothing is uploaded; the depot is still made and checked.

## Before the first upload: what is still open

- [ ] Likely7 signs the section 7 permission in NOTICE.md.
- [ ] Check the RTX Video SDK licence for `nvngx_vsr.dll` and `nvngx_truehdr.dll` (see the table).
- [ ] Likely7 decides about the startup music.
- [ ] Keep Apex Compute's written approval for shipping ANR with the project's records.
- [ ] Make VeyraPushFPS's own Discord application and put its id in `brand::kDiscordApplicationId` (until then the
      Discord status row is not offered).
- [ ] Code signing for `VeyraPushFPS.exe` (`packaging/signing/README.md`): not required by Steam, but it avoids
      SmartScreen and anti-virus warnings.
- [ ] Store page copy and art: `packaging/steam/README.md`.
