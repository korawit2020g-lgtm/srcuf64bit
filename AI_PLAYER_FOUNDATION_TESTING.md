# AI Player Foundation — Phase 1A: build guide

## Build these targets

Build only the `Lib_Client` project for compile/link validation. It contains the new foundation module:

- `Lib_Client/G-Logic/AIPlayerFoundation.cpp`
- `Lib_Client/G-Logic/AIPlayerFoundation.h`

The project registration is in `Lib_Client/Lib_Client.vcproj`. Build both configurations if you want to validate both compiler settings:

1. `Lib_Client` — `Debug|Win32`
2. `Lib_Client` — `Release|Win32`

In Visual Studio, open `RanOnline.sln`, select the requested configuration, then use **Build > Build Lib_Client** (or right-click `Lib_Client` in Solution Explorer and choose **Build**). Building `ServerField`, `ServerAgent`, `GameClient`, or the full solution is not needed for this detached module. The module is not wired into any server lifecycle, and building a server executable will not make an AI appear in game.

This repository uses Visual Studio 7.1-era `.sln`/`.vcproj` files. If the installed Visual Studio requests project migration, build the migrated `Lib_Client` project and keep the original files backed up according to your normal workflow. The current command-line MSBuild on this machine rejected the legacy solution format, and `devenv.com` exited before compilation, so there is no verified build result yet.

## What this build verifies

It verifies that `AIPlayerFoundation.cpp` compiles into the `Lib_Client` library in the selected configuration. It does not run a test harness, start `ServerField`, spawn an actor, register an online account, enter an AFK zone, or grant an AFK reward.

## Detached module behavior

The subsystem has no `GLChar`, Agent, Field transport, or DB references. It stays OFF unless built with `UF_AI_PLAYER_FOUNDATION` and enabled at runtime. Even when enabled, identities registered by the current API are unbound; `Step()` rejects them as `REJECT_UNBOUND_IDENTITY`. No actor-control adapter or spawn path exists in this phase.

## Runtime/game test status

This phase is not ready for an in-game AI test. That requires the next implementation phase: Agent-owned identity lease, local endpoint, persistence policy, and Field spawn/land/ready/despawn integration. Keep this foundation build separate from a live Field deployment.
