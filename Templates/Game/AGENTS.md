# Game development guide for agents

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

Keep local decisions in this section when updating the shared guide. For each exception, identify the affected system, the default it replaces, the rule to follow, and why. For an additional requirement, describe when it applies and how to verify it.

### Local exceptions and additions

Add a subsection for each project rule as needed. Leave this area empty when the shared defaults are sufficient.

### Project reference

Copy this file to the new repository root as `AGENTS.md`. Fill in this reference with verified project details. Merge existing local instructions when the repository already has a guide. Mark unknowns explicitly and update the notes as the project evolves.

| Record | Include |
|---|---|
| Game and constraints | Core loop, target platforms, input, accessibility, performance budget |
| Entry points | Engine and version, startup scene, simulation owner, closest example feature |
| Creative direction | Art bible, approved examples, sound references, glossary, user corrections |
| Content pipeline | Editable files, stable IDs, generated outputs, validator, asset conventions |
| Development | Exact setup, build, launch, reload, scenario selection, logs |
| Verification | Fast tests by system, integration command, known test environment limits |
| Compatibility | Save location, migration policy, multiplayer authority, release data |
| Delivery | Package command, output location, smoke checks, distribution boundaries |
| Continuity | Decision records, migration history, known issues, current priorities |
