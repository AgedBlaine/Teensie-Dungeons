# Teensie Dungeons for Windows

Download the Windows ZIP from [GitHub Releases](https://github.com/AgedBlaine/Teensie-Dungeons/releases) and extract it. Open Teensie Dungeons.exe. See [the guide](Guide.txt) for controls, Steam co-op and Studio.

## Build

Use Windows x64, Visual Studio 2022 C++ Build Tools with the Windows SDK, and the Steamworks SDK. This workspace has the Steamworks 1.65 development headers and win64 redistributables under `../.tools/sdk`. On another machine set `STEAM_SDK` to the extracted SDK directory containing `public/steam` and `redistributable_bin/win64`. Keep the SDK private. The source tree includes raylib 5.5, Dear ImGui 1.91.8 and nlohmann/json 3.10.5.

From the project root, run the following in PowerShell.

```powershell
.\Cpp\Build.cmd
.\Cpp\Package.ps1
```

Build.cmd statically links the C++ runtime and rendering libraries. It writes to `Cpp/dist` and caches objects in `Cpp/build`. Remove that cache before replacing library sources. The package script runs the silent hidden verification suite and writes `Cpp/Teensie-Dungeons-Windows-x64.zip`. It leaves the installed Windows folder alone. The checks require an OpenGL 3.3 desktop session. The report is in `Cpp/verify.log` and the previews are in `Cpp/dist`.

## Data and code

- [data/catalog.json](data/catalog.json) contains the migrated Studio balance, classes, gear, skills, enemies, summons and dungeon. Array positions are persistent IDs. Preserve their order. [studio.hpp](studio.hpp) validates and saves local edits separately. Steam co-op uses the shipped catalog with the reviewed changes in `data/release-rules.json`. Local Studio saves apply in solo play. To prepare the next release, run the built game with `--export-rules` to write a validated patch beside the executable. Review it before copying it into `Cpp/data` and rebuilding. Regenerate the patch if you change the baseline array order.
- [game.hpp](game.hpp) contains the turn and inventory rules. [physics.hpp](physics.hpp) simulates a seeded rigid-body tumble, reads the upper face and provides the frames to draw.
- [main.cpp](main.cpp) runs the game loop. [backend.hpp](backend.hpp) bridges raylib and ImGui. [render.hpp](render.hpp), [screens.hpp](screens.hpp) and [battle.hpp](battle.hpp) draw the original sprites, menus, shop, dice, party and combat cards.
- [network.hpp](network.hpp) implements Steam lobby callbacks, build validation, host decisions and command replication. [tests.hpp](tests.hpp) exercises game rules, the packet flow with two in-memory endpoints, pointer input and rendering. The verification switch skips Steam initialization, sound and personal saves.

## Steam development

Host Game creates a four-person friends-only lobby using the Steamworks matchmaking API. Protocol 6 adds per-player Runeforge choices and sends typed binary messages. Slot edits, undo and the first swap selection stay local. Cast, Use and Reroll carry the placements they depend on. The host validates them before committing. Players need matching builds. The host checks Steam sender identity, seat, turn, command legality and revision. Clients replay accepted commands using the shared seed. The catalog fingerprint detects accidental differences. This prototype assumes a trusted host and friends. It has no dedicated server, anti-cheat service or reconnect snapshots. Use identical Windows builds and bump the packet magic and lobby marker when changing the wire format or simulation rules.

The silent `--verify-steam` switch needs a signed-in Steam client. It checks App ID 480, creates a private lobby without invites, sends real binary packets, checks their replay and leaves. Read `steam-check.log` beside the executable. The offline suite also runs a host and guest against the release rules.

For a live two-account check, run the same build on two PCs signed into different Steam friend accounts. Host, copy the ID, join, ready up and start. Confirm both screens show the same path results. Have the guest recommend a route. Test guest dice, merchant purchases, leaving a lobby and takeover of the vacated seat.

Steam App ID **480** is for development. Before distribution through Steam use the assigned Teensie Dungeons ID, remove the development steam_appid.txt from the depot, and validate startup, invites and overlay on the actual Steam branch. No web server, Caddy route or port forwarding is used by this Windows client. Browser and legacy HTTPS room links are separate.

## Rollback

[The local archive](../Archive/Teensie-Godot-rollback.zip) preserves the previous source, player files, previews and Windows hosting scripts. Extract into a separate folder to inspect or recover that version. The original browser prototype lives in `../Browser` and source artwork in `../source-exports`.

## Standalone audio editor

The [Sound Studio app](<E:/Tools/Sound Studio/Sound Studio.exe>) has [its own source and guide](<E:/Tools/Sound Studio/README.md>). F1 → Sounds launches its Teensie Dungeons project on developer installs with a SoundStudio.local marker beside the executable. The installed Windows folder has this marker. Create an empty marker in Cpp/dist to enable the same behavior on a fresh development build. The client reloads the local project on save. Move the marker aside to test the portable mix. Sound settings are local and independent of the multiplayer catalog.

Author in Cpp/data/sounds.json and Cpp/data/Sounds. Studio links to Cpp/data. Build.cmd and Package.ps1 use the game assets directly. Keep the Studio DSP and schema compatible with the game copy.

The silent --verify-studio switch checks the external project against the game mix and exercises the same process launch path as F1. It starts the editor in hidden verification mode and waits for the result.

Playback uses the shared raw-sample mixer. Each event selects independently per layer, applies the sample effects including vibrato, tremolo, EQ and reverb, then mixes layer gain, playback pitch and delay on one clock. Mute stops active mixes including pending starts. The optional layers entry replaces the corresponding legacy pool. Package.ps1 collects WAVs across all layers. Run --verify on the extracted ZIP and --verify-studio on the developer install after audio changes.
