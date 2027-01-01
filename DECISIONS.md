# Decisions

## D1. Tier 1 (laptop) for this computer: approved by the owner, 2027-01-01
Probe, 2027-01-01: Intel Iris Xe (integrated), i7-1365U (10 cores, 12 threads), 32 GB RAM, 123 GB free disk.
- Integrated graphics allows Tier 1 only. CPU and RAM would have met Tier 3.
- The probe's 2 GB of graphics memory is the driver's figure. Unreal sees 128 MB dedicated and about 16 GB shared with the system.
- The engine log confirms the limit: `atomic64 unsupported`, so DX12/SM6 is refused and the engine falls back to DX11/SM5.
- With SM5 in 5.9, Nanite, virtual shadow maps, hardware ray tracing and MegaLights are not available (checked in `DataDrivenPlatformInfo.ini`, `RenderUtils.cpp` and `MegaLights.cpp`). Lumen is allowed on SM5, but Tier 1 does not use it.

| Value | Estimate (spec) | Measured |
|---|---|---|
| Frame target | 30 fps | measured at the end of stage 1 |
| Render scale at 1080p | 60 to 70% | measured at the end of stage 1 |

## D2. Existing project settings do not fit Tier 1: change in stage 1
`DefaultEngine.ini` targets DX12/SM6 with Lumen, hardware ray tracing, virtual shadow maps and Substrate. Stage 1 moves these into device profiles and tier assets, so higher tiers keep them. Nothing has been changed yet.

## D3. Compiler: Visual Studio 2022 17.14 with MSVC 14.44
- No Visual Studio or Windows SDK is installed. UnrealBuildTool reports `Win64 - buildable: False`.
- `Windows_SDK.json` prefers MSVC 14.44 or 14.50 and bans 14.51. This engine build was compiled with 14.44.
- Visual Studio 2022 is chosen so that a default install cannot pick up a banned version.
- Content-only packaging works without it (tested). C++ modules do not.

## D4. Personal Git only
This repository uses the owner's personal identity and GitHub account (TharunSai3508), with GitHub's no-reply email, set in the local Git config. The global config on this computer is a work account and must not be used here. Check `git config --local user.email` after every new clone. Branches: `develop` for work, `master` for approved stages.

## D5. Project name in code: CityGame
Neutral, so the public title can change freely. The `.uproject` was renamed on 2027-01-01. Android package: `com.tharunsai.citygame`. The Android file server plugin is disabled in the `.uproject`, because the editor otherwise writes a new security token into `DefaultEngine.ini`, which is public.

## Open
- Mass and ZoneGraph are both marked experimental in 5.9. Evaluate at stage 8, as the spec asks.
