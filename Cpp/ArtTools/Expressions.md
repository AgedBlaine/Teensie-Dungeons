# Creature expressions

Start with the creature's own panel in `source-exports/Enemy Group.jpg` or the corresponding hero reference. Zoom in on the head. For each sprite, write down these details before prompting.

* Eye silhouette, spacing, gaze, pupil size, iris color, lids and whether there are brows at all
* Mouth shape and position, how much of the mouth is visible, and any exposed teeth or beak
* Resting emotion, head tilt, posture and what hides behind equipment

Carry those observations into each sprite's prompt individually. The player's explicit corrections take priority. Use the existing sprites as references for thick dark contours, saturated colors, cel shading and chibi proportions. Keep combat poses expressive without adding aggressive eyebrows, an open shouting mouth or a grin by default. Preserve stillness, awkwardness, eerie blank stares and missing features where they define a character. A faceless creature stays faceless.

## Approved design direction

| Creature | Face and pose |
|---|---|
| Slime | Cute round eyes, no mouth |
| Earthwyrm | Black bead eyes, quiet closed mouth |
| Bogren family | Unnerving vacant round red eyes, silly stare, closed beak. Stonewall peeks above the shield with its body hidden |
| Hobgoblin | Closed mouth with protruding tusks |
| Both basilisks | Closed jaws, empty pale blue piercing eyes |
| Hillgigas | Doofy little eyes and straight mouth line just beneath them |
| Flaming Prankster | Tiny yellow eyes |
| Water Weird | Huge pupils, tiny sweet smile |
| Iron Doll | Small blank doll eyes |
| Wind Spirit | Serene expression and relaxed pose |
| Mana Mites | Faceless stars |
| Shrub Man | Uncanny spiral eyes |
| Turtle | Sleepy, smooth shell without moss |
| Snake Chronomancer | Limbless coils, relaxed golden slit eye, forked tongue, clock clasp on cloak. No hand or held hourglass. |
| Earth Familiar | Upturned stone fangs |

## Acceptance checks

Keep the source sheets outside the runtime data directory. Request full bodies on transparent backgrounds with clear gutters. Check at the 179-pixel battle size and again at carousel size. Compare neighboring characters for repeated eye shapes and expressions. If the face reads incorrectly, regenerate that cell before packing. Compare unused cells against the previous sheets pixel for pixel. Preserve the 5 by 2 atlas order and the custom boundary between Molten Maw and Tetra Djinn in `sprite_sheets.hpp`.
