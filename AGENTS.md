# Creature art

Before generating or revising a creature, read [the expression guide](Cpp/ArtTools/Expressions.md). Use the original design for anatomy, pose, expression and personality. Use the shipped sprites for linework, rendering and scale. Preserve any creatures outside the requested changes.

## Matching the Teensie Dungeons heroes

1. Find the hero in [the original cards](source-exports/character_card.png) and the current [first](Cpp/data/Art/party0.png) or [second](Cpp/data/Art/party1.png) sheet. Check the class Sprite override before picking a cell. Inspect both the full-size art and its thumbnail. List what must stay fixed, including eye shape, expression, pose, grip, proportions and overlap order. Explicit player corrections take precedence.
2. Edit one character at a time. Use the current character as the edit reference and two neighbors as style references. The Rabbit Knight demonstrates metal and clean outlines, the Puppy Wizard shows cloth and magic, and the Mouse Warlock shows pale fur and tiny facial features. Match their rendering while keeping each character's own anatomy and expression.
3. Draw a compact full-body silhouette with a large head, short limbs, readable hands and planted feet. Use smooth, continuous near-black outer contours roughly 3–4 pixels wide at 179 px, with thinner tapered seams inside. Match the nearest existing contour at every joint. Keep negative space around ears, fingers, weapons and wings. No sticker rim, backdrop, floor shadow or labels.
4. Light from above left. Block each material into a saturated local color, one broad shape of deeper colored shadow and a smaller light plane. Soften the transition sparingly. Reserve tiny bright glints for eyes, metal, gems and magic. Keep fabric folds broad. Avoid fine grain, leathery veins, realistic joints and harsh gradients. New parts must have the same ink weight, lighting direction and level of detail as the body.
5. Preserve these corrections. Beetle's fire sits in front of the palm and moves with the body. Weasel's bowstring crosses in front. Frog has no rear gas cloud. Vampire Bat has upright pink-lined ears, dusty gray fur, two upright oval eyes and a slight frown with a small fang at each corner, an upturned casting hand and dark crimson wings behind the shoulders. Keep the high collar and omit the cape. Rat Warrior has short angry brows, a long muzzle and scruffy fur. Fish Pirate stands on a tail fin and a wooden peg, with no feet.

## Packing and review

Keep editable originals in `Cpp/ArtTools/Heroes`. Keep proposals in `Previews` until the user chooses one. Use `Cpp/ArtTools/Pack-Heroes.ps1` to rebuild the two 5-by-2 runtime sheets. The cell widths vary. Match the boundaries in `Cpp/sprite_sheets.hpp` and retain transparent gutters. The original sheets in Heroes are packing inputs. Never use the output as the next input. Add new revisions to the packer, keeping the renderer independent of individual hero names.

Compare the revised cell with its neighbors on a dark dungeon background at 179 px and at 50 px. Check outlines, feet, mirrored poses, miniature readability and the grayscale target state. Verify every pixel outside the edited cells remains unchanged. Run the silent Windows verification and check the packaged art for leftover loose sprites.

# Audio

Read [the shared Sound Studio instructions](<E:/Tools/Sound Studio/AGENTS.md>) before audio work. Maintain the editor and sound authoring tools in that external project. Keep only game playback, game assets, packaging and the F1 integration here.

# Windows development

Use Cpp/Build.cmd for incremental development builds. The root launcher prefers Cpp/build/dev/bin. For data or art changes, use Cpp/Verify.ps1 catalog -AssetsOnly, or the floors or combat suite as appropriate. Omit -AssetsOnly after code changes. Use the full suite for rendering and integration checks. Cpp/Package.ps1 builds and verifies the optimized release when packaging is requested. See Cpp/README.md for the floor schema, build commands and preview options.

Edit shared game data in Cpp/Content. Build-Content.cjs assembles Cpp/data/catalog.json on every sync. Keep numeric prefixes stable and append new IDs. Use Cpp/Build.cmd pack after updating supported art masters. Use Cpp/Preview.ps1 hero, enemy or floor followed by its ID for a single capture. Focused Verify.ps1 suites include lab, studio, inventory, passives, replay and render.
