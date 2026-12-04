# Indie Cross source-note behavior matrix

Status: reference audit only. This file records behavior observed in the public Indie Cross 1.5.0 source reference. It is not a claim that the Xbox 360 runtime already implements these effects. Before implementation, compare the user's 36-part target archive against this reference and lock the exact target build.

## Note decoding
- Normal songs use dataJump 8; Bonedoggle uses dataJump 12.
- Lane is raw note data modulo 4.
- Custom note type is integer division by dataJump.
- Player/opponent/player-three ownership is encoded separately in the remaining data bits and must not be discarded.

## Custom note behavior observed in the reference

| ID | Reference meaning | Hit behavior | Miss/late behavior |
|---:|---|---|---|
| 0 | Standard | Normal hit/scoring | Normal miss rules |
| 1 | Blue bones | Special hazard; hitting invokes big-hit penalty | Despawns without normal miss |
| 2 | Orange bones | Normal successful hit path | Invokes big-hit penalty |
| 3 | Ink | Advances ink damage/progression, ink sound/feedback, vocals muted | Despawns as a special note |
| 4 | Death ink / death note | Invokes big-hit penalty | Despawns as a special note |
| 5 | Parry | Uses Cuphead card meter and parry feedback | Despawns as a special note |
| 6 | Tricky | Special hit animation path | Uses normal miss handling |
| 7 | Flash | Special successful hit path | Triggers flash sequence and audio/visual feedback |
| 8 | Nightmare-run standard | Standard hit path | Standard miss path |
| 9 | Tunnel death | Invokes big-hit penalty | Despawns as a special note |
| 10 | Tunnel ink | Ink progression behavior | Despawns as a special note |
| 11 | Blue bounce | Invokes big-hit penalty | Despawns as a special note |
| 12 | Orange bounce | Successful hit path | Invokes big-hit penalty |
| 13 | Devil fire | Successful contact applies a health penalty and burn feedback | Despawns as a special note |

## Important mode rules
- The source has a mechanic difficulty/mode setting. In the source, some hazards can be lethal in the strictest mode and apply health penalties in less strict modes.
- Mechanics can be disabled in ordinary songs, but Nightmare songs retain selected mechanics.
- Note hit windows are not uniform: several hazard types use a narrow window, orange bones use a wider window, and sustain notes use asymmetric windows.
- The note visuals, sustain availability, offsets and downscroll behavior are type-specific. A runtime that only preserves the numeric ID is not feature parity.

## Boss/song systems that require separate state machines
- Sans encounters: attack/dodge prompts, blue/orange timing, battle HUD and attack cooldowns.
- Cuphead encounters: card/parry meter, dodge and attack interactions, encounter-specific HUD and bullet patterns.
- Bendy encounters: ink progression/overlay, flash events, encounter actors and stage transitions.
- Devil encounters: attack patterns, fire-note behavior, card/attack/dodge interactions and encounter-specific transitions.
- Other songs also use custom per-song choreography, stage/camera changes, videos, intros/outros and scripted events.

## Xbox 360 implementation acceptance
For each note type and boss system:
1. Verify the exact behavior against the user's target archive, not only the public reference.
2. Implement the gameplay state/effect in native C with deterministic song-clock timing.
3. Add host regression tests for hit, miss, timing-window and mode variants.
4. Wire the corresponding character, HUD, sound and stage feedback.
5. Test the complete sequence on Xbox 360 hardware.

Do not mark a feature complete merely because its enum, chart parser or XEX compiles.
