# Teensie Dungeons — agent guide

Read [Project-specific instructions](#project-specific-instructions) before making changes. Those instructions may add requirements or override the shared defaults for a particular part of the game. Where they differ, follow the project rule within its stated scope. The shared defaults still apply everywhere else.

## Development philosophy

Build games that are enjoyable to play, intuitive to author, efficient to develop, and inexpensive to expand. Give designers direct control over content and balance. Preserve established creative direction and existing gameplay behavior unless the user requests a change. Invest in reusable systems that make each subsequent addition easier. Leave the project ready for another developer or agent to continue confidently.

**The second enemy, level, item, or quest is a test of the architecture.** A designer should be able to create a meaningful variation with the tools and content already in the project.

## How to collaborate with the user

- **Use C++ as the game’s development base.** Before adopting a different base, explain why C++ is a poor fit, what the alternative would improve, and what tradeoffs it introduces. Obtain the user’s explicit approval before proceeding. Supporting scripts and tools may use other languages while the game remains based on C++.
- **Game and art design.** Ask probing questions about meaningful creative decisions. Explore the intended player experience, gameplay tradeoffs, and visual direction. Offer a recommendation and explain how the options would affect play or appearance. Build on decisions the user has already made.
- **Structure and development.** The user defers to the agent on architecture, code organization, tooling, and implementation. Use your judgment and proceed independently. If a technical choice would materially change gameplay or art direction, ask about that creative consequence.

## Start here

1. Inspect the working tree and preserve unrelated changes. Identify the active game target, the editable sources, and the generated outputs.
2. Follow the closest existing feature from authored content through loading, gameplay, presentation, persistence, and tests. Reuse its conventions where they work.
3. Describe the observable result and what must stay unchanged. For a refactor, capture current behavior first. For a new game, build one small playable loop with a clear goal, feedback, outcome, and restart.
4. Make the smallest complete change. Exercise it in the running game or a representative simulation. Record what you checked and any limits.

## Mechanical cohesion

- Before proposing a mechanic, inventory related actions, resources, constraints, and rewards. Identify a player decision the current game rarely asks for.
- Give each addition a distinct role. Look for tradeoffs, synergies, counterplay, and ways to make overlooked content useful. Introduce a currency, subsystem, or term only when existing ones cannot express the intended choice.
- Play through the interaction with and without the ideal combination. For example, a situational tool might open a safer route through an encounter while everyone else can risk a fight or spend a resource. Check that the tool is useful elsewhere and that the alternative remains worthwhile.

## Decide where a rule belongs

| Question | Recommended home | Example |
|---|---|---|
| Would a designer tune it or make another variant? | Authored content | Cost, timing, spawn weight, eligibility, reward |
| Does it vary by region, mode, or difficulty? | Shared default plus explicit overrides | A longer night in one region |
| Does it change during play? | Runtime state owned by the simulation | Remaining charges, opened doors, visited locations |
| Does it enforce correctness across many features? | A tested engine operation | Collision, legal movement, spending resources |
| Does it describe what the player sees or hears? | Presentation driven by resolved state or events | Animation, sound cue, tooltip, controller prompt |

Start with ordinary records and a few named operations. Add a new operation when existing ones cannot express a concrete design. Keep operations small enough to test independently. Avoid building a scripting language, generic framework, or editor for a hypothetical need. A unique mechanic can stay in a focused module until a second use clarifies what to share.

## Make content safe to change

- Maintain one editable source for each fact. Assemble runtime files reproducibly. Document which files are generated and how to rebuild them. Keep editable art and audio masters separate from packed outputs.
- Give records stable identities independent of display names, localization, and menu order. Preserve published IDs. Retire an ID or migrate references before removing it.
- Define field types, units, ranges, defaults, and legal combinations. Specify how overrides work. Missing, zero, false, and an intentionally empty list can mean different things.
- Validate references, prerequisites, incompatible options, and impossible outcomes before saving or shipping. Identify the offending record and field and suggest a correction. Keep the last valid state if loading or hot reload fails.
- Keep content definitions separate from each instance's mutable state. Two enemies sharing a definition must have independent health, timers, and effects.

## Give each module one job

Use the project's existing file and package conventions. These are responsibilities, not a mandatory folder layout.

| Responsibility | Interface |
|---|---|
| Content | Load, migrate, validate, and resolve definitions by ID |
| Simulation | Accept player or AI intent, validate it, update state, and report outcomes |
| Presentation | Read state and outcomes, render feedback, and collect intent |
| Authoring | Edit a draft, preview it, validate it, and save or revert it |
| Persistence and transport | Store or transmit versioned information and restore it safely |
| Verification | Construct small scenarios and assert observable outcomes |

Keep the main loop responsible for coordination. Extract a module when a rule has a distinct owner, changes independently, or needs isolated tests. Prefer a narrow function and explicit inputs over shared mutable globals. Keep engine-specific input, drawing, network, and filesystem calls at the edges. Respect the engine's native scene, component, and asset workflows.

## Resolve gameplay once

1. Map keyboard, controller, touch, AI, and remote input to the same gameplay actions where applicable.
2. Evaluate legality and cost against current state. Use the same evaluation for previews, disabled controls, AI, and execution. Return a useful reason when blocked.
3. Revalidate at commitment. Apply related costs and rewards together. A failed operation must leave state unchanged. Define trigger order, stacking, expiry, tie-breaking, and limits on chained effects.
4. Drive feedback from the committed result. Generate descriptions, probabilities, and previews from the same definitions. Preserve intentional custom flavor text.
5. For seeded play, isolate gameplay randomness from cosmetics. Keep ordering stable. Opening a preview must never consume a gameplay roll. For multiplayer, validate authority and content compatibility and test resynchronization or replay as appropriate.

### Worked example — a locked cache

A cache offers a key check, a price, and a reward. Store the required item ID, whether the key is consumed, the price, and the reward ID in its definition. Store whether this particular cache has opened in the save. The interaction checks the key, funds, and resulting inventory capacity before committing. The UI shows the same cost and rejection reason. Animation starts after success.

Create a second cache that requires a different key and gives a different reward by editing data alone. Test an exact payment, missing key, full inventory, a key consumption that frees the required slot, repeated activation, and reopening the save. If a second cache needs a new branch keyed to its name, revisit the boundary.

## Designer independence

- Expose frequently tuned mechanics, balance values, and starting conditions in the project's Studio or native editor. Build on the existing workflow. Show named or visual selectors, relevant fields, sensible defaults, and live previews.
- Support creation, duplication, editing, reordering, and safe deletion for repeatable content. Show affected references before deletion. Give designers undo, revert, and clear validation feedback without discarding their draft.
- Verify the workflow as a designer. Duplicate a record, change its behavior, preview it in play, save it, and reopen it. Routine variations should require no source edits.

## Creative continuity and art direction

- Establish a short art bible early. Record the original designs, approved in-game references, palette, proportions, lighting, visual hierarchy, and target display sizes. Keep explicit user corrections alongside the references they govern.
- Before a large creative batch, produce a small representative sample that includes a difficult case. Review it in context and carry approved decisions through the batch. For a targeted correction, preserve unrelated details and check neighboring assets for unintended changes.
- For character poses, preserve identity, anatomy, expression, grip, and equipment placement. Compare stable anatomical landmarks such as head size and foot position across frames. Extra canvas for a weapon swing should never shrink the character.
- Review environments, icons, UI, and animation at actual play size, including small, mirrored, and disabled states where relevant. For music and sound, compare approved references in the game mix and check transitions, loops, and the audibility of gameplay cues.

## Consistent terminology and presentation

- Maintain a central glossary for player-facing concepts. Use the same names, capitalization, units, signs, and timing language in gameplay, the editor, and documentation. Group related controls by the designer's task.
- When a description is blank, generate it from the rule using shared wording and formatting. Preserve deliberate custom copy. Check that the displayed amount, target, duration, and conditions match what happens in play.
- When a term changes, audit labels, tooltips, tutorials, localization, editor fields, and guides. Retain legacy identifiers where saves or integrations depend on them.

## Development speed as a design priority

- Keep a predictable launcher or one-command start at the project root. Document which build it runs and how to confirm the latest changes loaded.
- Separate data-only sync, incremental compilation, focused verification, and release packaging. Reload changed content safely, automate packing and validation, and avoid rebuilding unrelated assets.
- When a step repeatedly slows development, measure it, improve the underlying workflow, and record the faster command. Keep a reliable clean build for diagnosing stale outputs.

## Playtesting and developer tools

- Provide a sandbox suited to the genre. Let developers jump to a scene or encounter, spawn content, change stats and resources, apply or clear effects, and control randomness. Save the setup or record enough information to reproduce it.
- Make failures inspectable. Provide a chronological log of decisions and outcomes, relevant state changes, and reasons actions were rejected. Support screenshots and diagnostic reports. Keep developer overrides out of shared or competitive sessions.
- Test focus, cancellation, unavailable actions, and feedback with supported inputs. For controller issues, trace device detection, player assignment, bindings, and the resulting game action. Distinguish simulated input from a physical device test, including disconnect and reconnect.

## Reusable tools across projects

Look for repeated work in sound authoring, sprite packing, animation previews, localization, asset validation, content editing, builds, and packaging. Check for an existing tool before building another. Keep a small utility local until sharing it would save real maintenance or development time.

When a tool serves multiple games, give it a documented interface and a clear maintenance location. Keep project assets, presets, integration code, and game-specific validation with the game. Record compatible versions and how to test the exchange. Verify that the packaged game runs without the authoring tool installed.

## Migrate without changing the game by accident

Capture a representative old save and a few repeatable scenarios. Move one system at a time. Set defaults to the old behavior, including rounding, timing, selection order, and random draws. Compare outcomes before deleting the old path. Keep intentional balance changes explicit.

Version migrations. Run them on a copy, validate the result, and preserve player progress and custom content. Applying the migration twice should produce the same result. Test a new game, an old save, an edited save, and the shipped content. Keep experimental local settings separate from published defaults.

## Future agent continuity

Keep the project-specific instructions below as a short map to authoritative sources. Link to longer design records, creative references, and runbooks. Update the map when a change makes existing instructions inaccurate.

- Record important decisions and their rationale, approved creative direction, and explicit user preferences. Distinguish confirmed requirements from working assumptions.
- Document completed migrations, compatibility commitments, known limitations, and technical debt that could affect the next change. Include a reproduction case for unresolved bugs.
- Keep build, test, and packaging commands current. Leave the next agent a clear account of what works, what remains unverified, and which priorities the user has set. Retire obsolete instructions.

## Before handing off

- Test the normal case, a boundary, and a rejected action. Add a regression test for each fixed bug. For configurable mechanics, prove that changing the data changes play and restoring defaults restores behavior.
- Run the smallest relevant checks while iterating. Before delivery, run integration checks for affected systems. For release work, launch the packaged build from a clean location and check its assets and saves.
- Review the diff for unrelated edits, private data, temporary files, stale generated content, and accidental build artifacts. Document new controls and the fastest way to reproduce the result. Distinguish automated checks from hands-on playtesting.

## Project-specific instructions

Work in the Windows C++ game under [Cpp](Cpp). The browser prototype and source exports are references. Read the [development notes](Cpp/README.md) for setup and the [player guide](Cpp/Guide.txt) for controls. For a new game, copy the standalone [game development template](Templates/Game/AGENTS.md) and fill in its project-specific instructions.

Keep local decisions in this section when updating the shared guide. For each exception, identify the affected system, the default it replaces, the rule to follow, and why. For an additional requirement, describe when it applies and how to verify it.

### Local exceptions and additions

- **Catalog identity.** Published array positions are persistent IDs. Studio reordering changes display order only. Preserve retired slots and verify old saves and the release patch after migrations.
- **Creative review.** The creature art instructions below govern hero revisions, packing, and approval. Keep those visual decisions local to this game.
- **Audio tools.** Maintain the shared editor in its external project. Follow the audio instructions below before changing the integration.

### How to extend the game

Start with the closest working record in [Cpp/Content](Cpp/Content). Try to express the new design with existing rules. A second variant should usually need only a content edit. When a new operation is necessary, give it a single implementation, validation, an authoring control, readable player feedback, and a focused test. Keep balance changes separate from behavior-preserving migrations.

Keep the main loop in `Cpp/main.cpp` focused on coordination. Keep shared state and interfaces in `Cpp/game.hpp` small because changes there rebuild many files. Put substantial gameplay logic in focused implementation files and register new compilation units in `Cpp/CMakeLists.txt`. Follow existing editor and test modules. Keep hero, gear, and enemy names out of generic gameplay and rendering branches.

#### Find the right owner

Paths in this table are relative to `Cpp/`. The last column names the fastest relevant `Verify.ps1` suites.

| Change | Edit first | Runtime and Studio | Checks |
|---|---|---|---|
| Heroes and starting choices | `Content/Classes`, starting party and roster settings | `hero_selection.hpp`, `studio.hpp` | studio, full |
| Skills and techniques | `Content/Skills`, `EffectRules.json`, `Effects.json`, `TechniqueRules.json` under Content | `effects.cpp`, `technique_rules.hpp`, `technique_editor.hpp`, `card_text.cpp` | combat, studio |
| Conditions and recovery | `Content/Statuses.json`, `Content/Glossary.json` | `status_rules.hpp`, `statuses.cpp`, `status_editor.hpp` | combat, studio |
| Gear, passives and consumables | `Content/Gear`, `Content/Passives.json` | `passives.cpp`, `inventory.cpp`, `passive_editor.hpp`, `gear_editor.hpp` | passives, inventory |
| Enemy and summon decisions | `Content/Monsters`, `Content/Summons`, optional `Behavior` | `turns.cpp`, `commands.cpp`, Studio combat behavior | combat, replay |
| Floors, formations, rewards and shops | `Content/Dungeon`, gear availability and weights | `encounters.cpp`, `balance_settings.hpp`, `floor_editor.hpp`, `rules.hpp` | floors, inventory, lab |
| Routes and Mystery events | Dungeon `Routes` and `Events` | `route_rules.hpp`, `paths.hpp`, `mysteries.cpp`, `journey_editor.hpp`, `journey_validation.hpp` | floors, replay, studio |

#### Preserve game rules across systems

- Check the default and release catalogs before assuming a mechanic is missing. Reuse effect operations, status links, triggers, and conditions. Armor and Ward are distinct. Use **Armor** for the equipment stat. Leave descriptions blank for automatic text unless custom wording is intentional.
- Keep targeting, payment, and action legality in the simulation. Use the same checks for player input, AI, previews, and host commands. Default enemy and summon actions retain technique priority and random legal targeting. Test basic summons without techniques as well as technique users.
- Resolve depth-specific settings with `floorRule`, `floorDef`, and `bossLeg(depth)`. Test short and long floors, boss placement, the pre-boss camp, and progression beyond the last defined floor. Boss formations must contain the configured boss exactly once. Use the shared route rules for odds, highlights, and actual choices.
- For a new Mystery, add a record under Dungeon → Events. Floor 0 is shared. Give it a unique name, a weight, and one to three choices. Once-per-run events count on discovery. Required items are retained and HP loss is nonlethal. Test unaffordable costs, a full pack, leaving, and each outcome. Keep previews side-effect free and preserve the no-event fallback.
- Preserve seeded gameplay order, including the original shuffle when weights are equal. Keep cosmetic randomness separate. Check host permissions, command encoding, and replay together in `network.hpp`, `wire.hpp`, and `network_tests.hpp` when command semantics change.

#### Keep authored content, saves, and releases compatible

1. Edit shared defaults in `Cpp/Content`. The builder assembles `Cpp/data/catalog.json` during sync. Review the generated diff with its sources. Never renumber records to change display order. Append numeric IDs and preserve retired slots.
2. Update validation and Studio controls together. F1 edits a draft. Test save, undo, revert, and invalid input. Verify that opening a tab alone leaves the record clean.
3. Personal Studio catalogs are snapshots at `%APPDATA%/Teensie Dungeons/studio.json`. Add versioned migrations in `Cpp/catalog.cpp` for new defaults that existing users should receive. Preserve custom records and intentional deletions. The one-time `MysteryRevision` migration illustrates how to seed a formerly empty list. Use copies or in-memory fixtures for tests.
4. Steam co-op uses the shipped catalog plus `Cpp/data/release-rules.json`. Review how the patch affects changed defaults. Keep local experiments out of the release patch. See the development notes for the reviewed export workflow.

#### Fast feedback from the repository root

| Goal | PowerShell command or control |
|---|---|
| Compile and sync the development game | `./Cpp/Build.cmd dev` |
| Verify content using an up-to-date binary | `./Cpp/Verify.ps1 catalog -AssetsOnly` |
| Check a gameplay change | `./Cpp/Verify.ps1 floors` or the relevant suite above |
| Preview defaults without writing personal edits | `& '.\Teensie Dungeons.exe' --catalog` |
| Reproduce a scenario | F2 in solo play or from the menu. Record seed, floor, party, encounter, and steps |
| Run silent Windows integration checks | `./Cpp/Verify.ps1 full` |

Omit `-AssetsOnly` after code changes. Check the final `OK` in `Cpp/build/dev/quick.log` or `Cpp/build/dev/verify.log`. Inspect relevant captures under `Cpp/build/dev/bin` for visual changes. Keep the root launcher usable for testing. Report which catalogs and suites ran, behavior changes, and anything still unverified. Package only when requested.

### Creature art

Before generating or revising a creature, read [the expression guide](Cpp/ArtTools/Expressions.md). Use the original design for anatomy, pose, expression and personality. Use the shipped sprites for linework, rendering and scale. Preserve any creatures outside the requested changes.

#### Matching the Teensie Dungeons heroes

1. Find the hero in [the original cards](source-exports/character_card.png) and the current [first](Cpp/data/Art/party0.png) or [second](Cpp/data/Art/party1.png) sheet. Check the class Sprite override before picking a cell. Inspect both the full-size art and its thumbnail. List what must stay fixed, including eye shape, expression, pose, grip, proportions and overlap order. Explicit player corrections take precedence.
2. Edit one character at a time. Use the current character as the edit reference and two neighbors as style references. The Rabbit Knight demonstrates metal and clean outlines, the Puppy Wizard shows cloth and magic, and the Mouse Warlock shows pale fur and tiny facial features. Match their rendering while keeping each character's own anatomy and expression.
3. Draw a compact full-body silhouette with a large head, short limbs, readable hands and planted feet. Use smooth, continuous near-black outer contours roughly 3–4 pixels wide at 179 px, with thinner tapered seams inside. Match the nearest existing contour at every joint. Keep negative space around ears, fingers, weapons and wings. No sticker rim, backdrop, floor shadow or labels.
4. Light from above left. Block each material into a saturated local color, one broad shape of deeper colored shadow and a smaller light plane. Soften the transition sparingly. Reserve tiny bright glints for eyes, metal, gems and magic. Keep fabric folds broad. Avoid fine grain, leathery veins, realistic joints and harsh gradients. New parts must have the same ink weight, lighting direction and level of detail as the body.
5. Preserve these corrections. Beetle's fire sits in front of the palm and moves with the body. Weasel's bowstring crosses in front. Frog has no rear gas cloud. Vampire Bat has upright pink-lined ears, dusty gray fur, two upright oval eyes and a slight frown with a small fang at each corner, an upturned casting hand and dark crimson wings behind the shoulders. Keep the high collar and omit the cape. Rat Warrior has short angry brows, a long muzzle and scruffy fur. Fish Pirate stands on a tail fin and a wooden peg, with no feet.

#### Packing and review

Keep editable originals in `Cpp/ArtTools/Heroes`. Keep proposals in `Previews` until the user chooses one. Use `Cpp/ArtTools/Pack-Heroes.ps1` to rebuild the two 5-by-2 runtime sheets. The cell widths vary. Match the boundaries in `Cpp/sprite_sheets.hpp` and retain transparent gutters. The original sheets in Heroes are packing inputs. Never use the output as the next input. Add new revisions to the packer, keeping the renderer independent of individual hero names.

Compare the revised cell with its neighbors on a dark dungeon background at 179 px and at 50 px. Check outlines, feet, mirrored poses, miniature readability and the grayscale target state. Verify every pixel outside the edited cells remains unchanged. Run the silent Windows verification and check the packaged art for leftover loose sprites.

### Audio

Read [the shared Sound Studio instructions](<E:/Tools/Sound Studio/AGENTS.md>) before audio work. Maintain the editor and sound authoring tools in that external project. Keep only game playback, game assets, packaging and the F1 integration here.

### Additional Windows tools

The root launcher prefers `Cpp/build/dev/bin`. Use `./Cpp/Build.cmd pack` after updating supported art masters. Use `./Cpp/Preview.ps1 hero 3` for a single capture, substituting the desired type and ID. Heroes and enemies are zero-based and floors start at 1. The `render` suite checks floor rendering. `./Cpp/Package.ps1` builds and verifies the optimized release.
