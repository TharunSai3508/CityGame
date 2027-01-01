# Decisions

## D1. Tier 1 (laptop) for this computer: approved by the owner, 2027-01-01
Probe, 2027-01-01: Intel Iris Xe (integrated), i7-1365U (10 cores, 12 threads), 32 GB RAM, 123 GB free disk.
- Integrated graphics allows Tier 1 only. CPU and RAM would have met Tier 3.
- The probe's 2 GB of graphics memory is the driver's figure. Unreal sees 128 MB dedicated and about 16 GB shared with the system.
- The engine log confirms the limit: `atomic64 unsupported`, so DX12/SM6 is refused and the engine falls back to DX11/SM5.
- With SM5 in 5.9, Nanite, virtual shadow maps, hardware ray tracing and MegaLights are not available (checked in `DataDrivenPlatformInfo.ini`, `RenderUtils.cpp` and `MegaLights.cpp`). Lumen is allowed on SM5, but Tier 1 does not use it.

| Value | Estimate (spec) | Measured |
|---|---|---|
| Frame target | 30 fps | 62.8 fps day, 62.9 fps night (stage 1 stand-in, worst 1% about 25 ms) |
| Render scale at 1080p | 60 to 70% | 65% kept until real content exists |
| Graphics memory | none given | 405 MB peak (stage 1 stand-in) |

## D2. Project settings changed for stage 1: done
The project keeps DX12/SM6 for the higher tiers, and falls back to DX11 by itself on this laptop. Lumen, shadows, Nanite and ray tracing are switched by the tier assets; texture sizes by `DefaultDeviceProfiles.ini`. `Tools/Package.ps1 -Tier 1` cooks only DX11 shaders. The hardware profile changed from mobile to desktop, bloom and ambient occlusion are on, and path tracing is off.

## D3. Compiler: Visual Studio 2022 17.14 with MSVC 14.44
- No Visual Studio or Windows SDK is installed. UnrealBuildTool reports `Win64 - buildable: False`.
- `Windows_SDK.json` prefers MSVC 14.44 or 14.50 and bans 14.51. This engine build was compiled with 14.44.
- Visual Studio 2022 is chosen so that a default install cannot pick up a banned version.
- Content-only packaging works without it (tested). C++ modules do not.

## D4. Personal Git only
This repository uses the owner's personal identity and GitHub account (TharunSai3508), with GitHub's no-reply email, set in the local Git config. The global config on this computer is a work account and must not be used here. Check `git config --local user.email` after every new clone. Branches: `develop` for work, `master` for approved stages.

## D5. Project name in code: CityGame
Neutral, so the public title can change freely. The `.uproject` was renamed on 2027-01-01. Android package: `com.tharunsai.citygame`. The Android file server plugin is disabled in the `.uproject`, because the editor otherwise writes a new security token into `DefaultEngine.ini`, which is public.

## D6. Camera controls: agreed with the owner, 2027-01-01
Move with WASD, arrow keys or the screen edge. Rotate with Q and E, tilt with R and F. Rotate and tilt by dragging with the middle button, or with Alt and the left button (for touchpads). Zoom towards the pointer with the wheel. Shift moves faster. Without Alt, the left and right buttons stay free for tools.

## D7. Stage 1 benchmark uses a stand-in city
The 50,000-citizen city of the spec needs stages 4 to 8. Until then the benchmark flies over plain boxes with the tier's vehicle and pedestrian counts, and the result file says `stand-in`. Tier 1 beat its target by over 40%, but Tier 2 needs Shader Model 6, which this graphics chip does not support, so the tier stays at 1. The spare time is for real buildings, roads and lights. The GPU time it reports equals the whole frame time on DX11, so do not read it as a separate measurement.

## Open
- Mass and ZoneGraph are both marked experimental in 5.9. Evaluate at stage 8, as the spec asks.
