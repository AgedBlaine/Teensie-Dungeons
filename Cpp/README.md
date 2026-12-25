# Teensie Dungeons for Windows

Download the Windows ZIP from [GitHub Releases](https://github.com/AgedBlaine/Teensie-Dungeons/releases) and extract it. Open Teensie Dungeons.exe. See [the guide](Guide.txt) for controls, Steam co-op and Studio.

## Build

Use Windows x64, Visual Studio 2022 C++ Build Tools with the Windows SDK, and the Steamworks SDK. This workspace has the Steamworks 1.65 development headers and win64 redistributables under `../.tools/sdk`. On another machine set `STEAM_SDK` to the extracted SDK directory containing `public/steam` and `redistributable_bin/win64`. Keep the SDK private. The source tree includes raylib 5.5, Dear ImGui 1.91.8 and nlohmann/json 3.10.5.

Install Node.js 20 or newer for catalog assembly and the Visual Studio C++ CMake tools component, which includes Ninja. Run these commands in PowerShell from the project root.

| Command | Purpose |
| --- | --- |
| `./Cpp/Build.cmd` | Incrementally rebuild the development game and sync changed data. |
| `./Cpp/Build.cmd assets` | Sync changed files without starting a compiler. Relaunch the game to load them. |
| `./Cpp/Verify.ps1 catalog -AssetsOnly` | Sync and validate default, release and personal catalogs. |
| `./Cpp/Verify.ps1 floors` | Build and check floor progression, boss formations, repeat behavior and migration. |
| `./Cpp/Verify.ps1 combat` | Build and simulate enemy turns. |
| `./Cpp/Verify.ps1 full` | Run the silent Windows integration and rendering suite. |
| `./Cpp/Build.cmd release` | Build the optimized game into Cpp/dist. |
| `./Cpp/Package.ps1` | Build the release, run full verification and create Cpp/Teensie-Dungeons-Windows-x64.zip. |

Use -AssetsOnly with any verification suite after data-only edits. Quick suites run without a graphics window. Full verification needs an OpenGL 3.3 session. Development logs and screenshots live under Cpp/build/dev and its bin folder. Release verification writes Cpp/verify.log and captures in Cpp/dist.

The root launcher prefers Cpp/build/dev/bin and falls back to Cpp/dist. Launch with `& '.\Teensie Dungeons.exe' --catalog` to preview data/catalog.json without loading or saving personal Studio edits. Launch normally to use your saved catalog. Studio edits made during catalog preview last only for the session.

Development and release builds have separate Ninja dependency graphs and precompiled headers. Encounters, commands, effects, passives, turns, inventory, migrations, card text and several test suites compile independently. Shared game.hpp changes rebuild all its consumers. The UI and rendering tests still compile together in main.cpp. Use `./Cpp/Build.cmd dev clean` for a full development recompile.

## Solo development

Press F2 from the main menu, party picker or a solo run with Studio closed. Choose a floor, a seed, a party, optional extra items and an encounter. Start at paths enters the selected floor through its normal route. Custom permits up to four enemies. Starting a test replaces the current run. On a hero turn after rolling, F2 exposes sliders for unspent dice. F8 writes preview.png beside the running game.

After editing source data or PNGs, run `./Cpp/Build.cmd assets`. F2 → Refresh art reloads changed PNGs between frames and retains the run. F2 → Reload base catalog returns to the menu, reloads the catalog and atlas layouts, and starts a temporary preview session. Personal Studio saves are bypassed until restart. Reload errors restore the previous content. These controls are unavailable in multiplayer.

Run `./Cpp/Preview.ps1 hero 3`, `./Cpp/Preview.ps1 enemy 39` or `./Cpp/Preview.ps1 floor 4` for a single hidden capture. Hero and enemy IDs are zero-based. Floors start at 1. The script syncs assets and prints the PNG path. Additional Verify.ps1 suites include lab, inventory, passives, replay, studio and render. Replay checks two in-memory peers. Studio checks the editors and render captures each floor. These suites accept -AssetsOnly.

## Editing shared content

[Content](Content) holds the source JSON. Edit individual records by numeric ID. To append an entry, use the next numeric filename prefix and a descriptive suffix. The builder rejects gaps and duplicate IDs. It assembles data/catalog.json automatically before sync. Direct edits to that generated file are overwritten. The runtime and release patch still use the original array positions. Existing personal catalogs keep their edits and receive appended records. Use catalog preview to inspect changed defaults.

- [Art registry](data/art-registry.json) maps hero poses and normalization percentages, die colors, icon IDs and enemy technique art. Add uniform atlas layouts under Sheets with Name, Columns and Rows. Append a Heroes entry and a Classes record with a matching Sprite index. Append icon pairs in Icons. Slot 28 stays reserved for the procedural pig. The older hand-cut atlases retain their custom boundaries.
- [Passives](Content/Passives.json) defines all 33 equipment presets. In F1 → Gear → Passives, enable **Custom passive** to copy the current preset. **Copy from** imports an independent copy from another item. Use **+ Rule** to link up to eight effects. A blank description updates as you edit. Undo and Revert work on the whole item.
- A rule specifies a trigger, condition, effect, target, amount and frequency. Studio offers only supported combinations. A single rule can omit its target when only one target is possible. Linked rules use a `Rules` array. Matching bonuses use the strongest amount. Transform rewards share the first transformation each battle.
- **Charge** stores a resource when you advance, fully block with Armor or use a technique with an HP cost. Amount controls gain. Capacity 0 means unlimited. Required is the minimum to activate, Spend is the cost, and Power sets the reward on a hit or spell hit. Pools reset each turn or battle. A separate piercing hit can trigger Quills again.
- Start a test with F2 and reopen F2 to review the last 50 passive events, including charges and skipped triggers. Run `./Cpp/Verify.ps1 passives` to check the presets, independent custom copies, validation and saved catalog migration.
- F1 → Dungeon → Balance controls path length, optional camp (0 disables it), formation sizes, boss rank, shop stock, gold and loot. The shop has six slots. Change gold pile size between runs. Floor settings → Floor overrides replaces individual defaults. The last floor repeats unless **End run after final boss** is checked.
- Dungeon → Encounters selects a weighted formation for the current depth and difficulty, falling back to the random roster. Path limits start at 1. A boss formation sets the exact ranks and must include the floor boss once. Otherwise the boss occupies rank 2 of 3 by default. Clear bonuses arrive in the boss chest.
- Monsters or Summons → Techniques → Combat behavior sets targeting, wounded or status filters, acting HP range and round timing per technique. Basic summons have this control on Details. Summons use their owner's HP. Set first round to 1 and interval to 2 for odd rounds, or start at 2 for even rounds. Without overrides, actions retain their original priority and random targeting.
- Gear → Details → Availability and drop weights sets independent merchant and loot floor ranges and weights. Last floor 0 removes the upper limit. Boss loot only affects drops. Use the separate Merchant stock checkbox for sales. Equal weights use the original shuffle.
- Dungeon → Routes assigns die faces and matching rules for the merchant and forge. Override the whole table for a selected floor or inherit the defaults. Displayed probabilities use the same rules as path selection.
- Dungeon → Events adds weighted Mystery events. Floor 0 means any depth. Once per run is recorded on discovery. The host can leave or choose among up to three outcomes. Gold costs are shared, required items are kept, and HP loss cannot kill. An encounter replaces that path. Empty pools show the fallback text without consuming a random roll. Run `./Cpp/Verify.ps1 floors` to test progression, route odds and event replay.
- [Effect rules](Content/EffectRules.json) maps each of the 44 effect IDs to a combat operation, parameters and generated card text. [Effects](Content/Effects.json) sets the Studio categories and order. To add a variant, give it a unique ID in both files and add its help text to [Glossary](Content/Glossary.json). A Strike can combine Pierce, Hits and a condition. For example, a three-hit piercing attack uses `{"Op":"Strike","Pierce":true,"Hits":3,"Text":"{hits} x {value} Piercing Damage"}`. Existing effects can override the default hit count.
- [Technique rules](Content/TechniqueRules.json) defines die requirements, the number of ranks that receive the Front bonus, available passive events, new technique templates and automatic Runeforge upgrade priority. Doubles still require two equal dice. An explicit upgrade takes precedence over automatic rules.
- In F1 → Skills, set the default form duration on Details. On a technique’s Effects tab, select a passive trigger or edit individual conditions, form duration, hit count, refund adjustment and rerolls. Previously attacked, Wounded and Has defense use the target’s state before the cast. An upgrade inherits the technique’s passive trigger unless overridden. A blank caption uses the catalog wording. Use `./Cpp/Verify.ps1 combat` to test new definitions, migration and enemy turns.
- [Glossary](Content/Glossary.json) supplies help text. [Presentation](Content/Presentation.json) holds weather presets and attack, impact and recoil settings. New behavior types still require code.
- `./Cpp/Build.cmd pack` fingerprints supported hero, recruit, icon, frost enemy and background inputs before syncing. Use `./Cpp/ArtTools/Pack-Changed.ps1 -Plan` to list pending outputs. An empty cache rebuilds supported sheets. Use -Index only to record already verified outputs. Prototype packers that write to .tools remain manual.

## Dungeon floors

In F1 → Catalog → Dungeon → Floor settings, select a floor or use Add floor to copy the selected floor. Set its name, background, weather, boss, size, hover and regular enemy pool. Use Encounters for fixed formations. Save changes for solo play.

For shared content, append a row to Floors in [the dungeon source](Content/Dungeon/000-mossroot-keep.json). The array order determines depth. Boss and Roster refer to zero-based Monsters IDs. Include a non-boss enemy. Including the boss in Roster allows it in regular battles. The boss occupies the middle slot in boss fights. Custom encounters apply to their exact depth and difficulty. Beyond the final row, its theme and roster repeat. ScalingStarts sets the first depth with extra HP and FloorHealth sets the increase per depth.

Weather accepts None, Embers, Fireflies, Rain or Snow. Background is the filename stem of a 2172 × 724 PNG in data/Art. For new enemies, append Monsters records and assign Atlas IDs. Register new evenly spaced PNG grids in [enemy-sheets.json](data/enemy-sheets.json) with Name, First, Columns and Rows. Use a free ID range beginning at 42 or higher. The cells run left to right then top to bottom. Grayscale variants are automatic. Run `./Cpp/Verify.ps1 floors -AssetsOnly` after syncing new content. New visual effects and new combat mechanics still need code.

## Data and code

- The generated [data/catalog.json](data/catalog.json) contains the migrated Studio balance, classes, gear, skills, enemies, summons and dungeon. Array positions are persistent IDs. Preserve their order. [studio.hpp](studio.hpp) validates and saves local edits separately. Steam co-op uses the shipped catalog with the reviewed changes in `data/release-rules.json`. Local Studio saves apply in solo play. To prepare the next release, run the built game with `--export-rules` to write a validated patch beside the executable. Review it before copying it into `Cpp/data` and rebuilding. Regenerate the patch if you change the baseline array order.
- [game.hpp](game.hpp) defines the gameplay interfaces. [turns.cpp](turns.cpp) resolves turns and [inventory.cpp](inventory.cpp) handles packing. [physics.hpp](physics.hpp) simulates a seeded rigid-body tumble, reads the upper face and provides the frames to draw.
- [main.cpp](main.cpp) runs the game loop. [backend.hpp](backend.hpp) bridges raylib and ImGui. [render.hpp](render.hpp), [screens.hpp](screens.hpp) and [battle.hpp](battle.hpp) draw the original sprites, menus, shop, dice, party and combat cards.
- [network.hpp](network.hpp) implements Steam lobby callbacks, build validation, host decisions and command replication. [tests.hpp](tests.hpp) exercises game rules, the packet flow with two in-memory endpoints, pointer input and rendering. The verification switch skips Steam initialization, sound and personal saves.

## Steam development

Host Game creates a four-person friends-only lobby using the Steamworks matchmaking API. Protocol 8 requires matching technique and status rules and supports per-player Runeforge choices. Slot edits, undo and the first swap selection stay local. Cast, Use and Reroll carry the placements they depend on. The host validates them before committing. Players need matching builds. The host checks Steam sender identity, seat, turn, command legality and revision. Clients replay accepted commands using the shared seed. The catalog fingerprint detects accidental differences. This prototype assumes a trusted host and friends. It has no dedicated server, anti-cheat service or reconnect snapshots. Use identical Windows builds and bump the packet magic and lobby marker when changing the wire format or simulation rules.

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
