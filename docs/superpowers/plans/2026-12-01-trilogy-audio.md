# Zork GBA trilogy audio implementation plan

## Scope and current budget

Add optional music and effects to the trilogy ROM. Start with a title theme, an underground loop, outdoor ambience, and short cues for confirmed interactions. Extend the sound bank in batches after playback and cue accuracy pass on GBA hardware. The White House demo is outside this first implementation.

The current build is 14,709,164 bytes. It has 112 bytes of EWRAM headroom and 232 bytes of IWRAM headroom before the existing minimum stack-reserve check. Recheck these measurements before implementation. Keep samples and metadata in ROM. Measure and reclaim memory before adding any streaming buffer or IRQ stack that cannot fit.

## Music and ambience

The current trilogy build uses four shared scene beds. Forest Ambience covers the White House exterior and interior, nearby woods, and selected outdoor areas. Deep Humidity covers Hades, crypts, and shadowed encounters. Cathedral in the Forest covers mirrors, museums, and selected magical interiors. The Cave Loop covers other playable rooms. Room IDs retain the same assignment across artwork variants. Pitch darkness uses Deep Humidity. The Loud Room uses a rushing sound under the Sound effects setting until the story quiets it. An accepted ECHO plays a brief reverberation. Ending screens use silence. The chapter map below records the original audition plan.

| Cue | CC0 source | Placement |
| --- | --- | --- |
| Title | [4 Chiptunes (Adventure)](https://opengameart.org/content/4-chiptunes-adventure) | Pick a short theme for the launcher and chapter selection. |
| Forest | [Forest Ambience by TinyWorlds](https://opengameart.org/content/forest-ambience) | White House exteriors and nearby woods. Keep the same loop position across adjacent rooms. |
| Underground | [8-Bit Cave Loop by Wolfgang_](https://opengameart.org/content/8-bit-cave-loop) | Default for selected underground regions. Audition it low enough to leave room for the text and effects. |
| Ominous | [Deep Humidity by TinyWorlds](https://opengameart.org/content/deep-humidity) | Hades and crypts. Check the loop seam before import. |
| Mirror and museum | [Cathedral in the Forest by congusbongus](https://opengameart.org/content/cathedral-in-the-forest-ambient-loop) | Zork III mirror halls and selected museum rooms. Test the pads and bells on the handheld speaker. |
| Completion | [8-Bit Victory Loop by Wolfgang_](https://opengameart.org/content/8-bit-victory-loop) or [Kenney Music Jingles](https://kenney.nl/assets/music-jingles) | Use a short one-shot on confirmed chapter completion. Audition separate death and revival cues. |

Use an explicit chapter and room-ID table. Unassigned rooms remain silent. Retain playback position within a zone and across pause, hints, map, inventory and text pagination. Update the zone when a turn actually changes the location or relevant story state. Start with simple transitions through silence and add fades after validating the playback budget. After restoring a save, derive the music from the restored room and state. Keep ambience and guidance cues quiet in sound-related puzzles such as the Echo Room.

### Music masters and edit targets

The lengths are measured from the source downloads. PCM estimates use 12,000 bytes per second for mono 8-bit audio and omit guards and alignment.

| Cue | Verified source file | Source length | First render target | Approximate PCM |
| --- | --- | ---: | --- | ---: |
| Title | Juhani Junkala [Chiptune Adventures] 4. Stage Select.ogg | 21.33 s | Audition the full cue first. Find a musical loop point or play the cue once and leave the launcher quiet afterward. | 256 kB at full length |
| Title alternate | Juhani Junkala [Chiptune Adventures] 1. Stage 1.ogg | 41.14 s | Audition a 12–20 s opening phrase if Stage Select feels too bright. Choose one title cue. | 144–240 kB |
| Forest | Forest_Ambience.mp3 | 44.74 s | Start with the full loop. Audition the decoded MP3 seam and correct encoder padding if audible. | Up to 537 kB |
| Underground | 8BitCave.wav, with cave_1.zip as a tracker-source alternative | 64.03 s | Start with a complete musical phrase, targeting 32–48 s if it loops cleanly. | 384–576 kB |
| Ominous | deep-humidity.ogg | 131.11 s | Choose a 25–40 s section with a consistent texture and build a clean loop. | 300–480 kB |
| Mirror and museum | forest_2_0.ogg | 136.97 s | Audition a 30–45 s section. Preserve the tail of the bell notes at the loop join. | 360–540 kB |
| Completion | 8bitvictory_0.ogg or the matching tracker source in victory.zip | 53.33 s | Render a 2–4 s musical phrase as a one-shot with its decay intact. | 24–48 kB |

If the first-choice edits land in those ranges, the six music and completion assets total roughly 1.86–2.44 MB. Freeze the budget from the actual renders. Stage 2 and Boss Fight are available in the title archive for audition later. They are outside the first music bank. [Title archive](https://opengameart.org/content/4-chiptunes-adventure) · [Cave masters](https://opengameart.org/content/8-bit-cave-loop) · [Victory masters](https://opengameart.org/content/8-bit-victory-loop)

In the conversion manifest, record source checksum, source and target sample rates, trim bounds, start and end sample indices for the loop, one-shot or loop behavior, normalization gain, and padded byte count. Edit loop points in decoded PCM and snap to a musically valid boundary. Check the seam repeatedly after resampling and quantization. Use the prototype's common starting levels as the audition baseline. Measure the final edited loop at −22 dBFS active RMS and the trimmed one-shot at −19 dBFS, with a −9 dBFS peak limit per source. Quiet starts or tails should not drive the gain. Apply one fixed gain to preserve a track's dynamics. Log source level, applied gain, resulting active RMS and peak. Flag tracks that land more than 2 dB below their class target because of the peak limit and compare them by ear before making any adjustment. Audition adjacent zones back to back with the GBA speaker at a normal reading volume and with story effects playing. Keep the source edit reproducible so a lower-rate or shorter render can be compared without redoing the cue map.

### Chapter music map and lifecycle

| Scope | First placements | Where to leave space |
| --- | --- | --- |
| Launcher | Title across chapter selection and the New/Restore slot screen. Keep one playback position between these screens. | Fade or stop on successful start or restore so the title never overlaps the new room's bed. |
| Zork I | Forest for West, North and South of House and the adjoining forest paths. Underground for the Troll Room and selected later maze and mine passages. Ominous at Entrance to Hades and the Land of the Dead. | Keep room interiors, the Echo Room and darkness caused by a lost light source quiet in the first pass. Resolve from the actual light state after the turn. |
| Zork II | Underground for selected caverns such as Great Cavern and the initial cave corridors. Ominous in the Crypt Anteroom and Crypt. | Keep the Bank, balloon basket and Wizard's Quarters without music initially. Their latch, ignition, tether and magic cues can establish the scene. |
| Zork III | Underground in the Crystal Grotto and Tight Squeeze. Mirror and museum cue for selected mirror corridor, inside-mirror and museum rooms. Ominous in selected dungeon approach rooms if they benefit from a separate bed. | Leave the lake, water slide and Royal Puzzle without a music loop initially. Let water or stone cues mark the important changes, and allow silence on the opening stair. |
| Endings and revival | Completion once the game confirms victory. Death and revival use separate short effects. | Clear queued navigation and room effects on a terminal event. Resume the current room's bed after a nonterminal revival. An ending loaded from a save remains quiet. |

Translate the named placements into chapter-scoped room IDs using src/chapter.h, the existing scene definitions and gallery checkpoints. Keep exact room membership in one table with separate precedence for launcher/endings, strong state overrides such as darkness, then room zones. Evaluate after committed transitions and restore, never during render or an availability probe. Screen overlays retain the room's loop and playback position. With music off, preserve the desired zone and start it once when music is enabled again. Leave the loop position out of save-game state.

## Menu and UI sound effects

The shortlist uses exact paths from [Kenney's CC0 Interface Sounds archive](https://opengameart.org/content/interface-sounds). Archive SHA-256 is f2193d072726d6758a5f7871b2dcc54dcce0d5c35c6f0a62f92549b327c81232. Source lengths are before trimming. These are audition choices, with one shipped take per cue initially.

| Cue | First candidate and source length | When it plays |
| --- | --- | --- |
| Focus tick | Audio/tick_001.ogg · 23 ms, or Audio/select_001.ogg · 43 ms | A fresh D-pad press actually changes the selected row in a launcher, menu, picker or dialog. Keep it the quietest cue. |
| Confirm or send | Audio/click_001.ogg · 100 ms | A valid A selection, or Start once a command has been accepted for submission. This acknowledges the button and carries no story-success meaning. |
| Back | Audio/back_004.ogg | B actually closes the current menu or returns to its parent. Use the same cue across nested menus. |
| Panel open | Audio/open_001.ogg · 148 ms | Pause, Bag, Nearby or another major panel opens. Use this in place of Confirm on that transition. |
| Panel close alternate | Audio/close_001.ogg · 148 ms | Audition against Back for major panels. Ship it only if a separate sound helps tell a major panel apart from a nested step. |
| Page advance | Audio/select_001.ogg · 43 ms | Successful page change in story text, word grids, the story log, or a help topic. Echo Room and long text reading can be silent if the clip becomes repetitive. |
| Hint reveal | Audio/confirmation_001.ogg · 290 ms | A deliberately requested hint step is revealed. Use a shortened, quiet take if necessary. Topic browsing keeps the normal focus cue. |
| Save or restore complete | Audio/confirmation_001.ogg · 290 ms | Emit once after save succeeds or restore reaches its playable prompt. Suppress the normal Confirm on this final outcome. |
| Invalid or failed | Audio/error_001.ogg · 165 ms | One gentle cue for explicit failed save/restore, command recovery, or a visible invalid-input response. Ignore repeated boundary taps and ordinary empty navigation. |
| Setting changed | Audio/toggle_001.ogg · 139 ms | A setting actually changes. Turning SFX off should stop the active UI sound immediately. |

### UI triggers to implement

- **Launcher and slot chooser.** Play Focus only when the selected chapter or slot action changes. A valid New/Restore choice gets one confirmation. Returning from the slot chooser to the launcher gets Back. Keep title music stable through these moves.
- **Explore, Paths, Bag, Nearby and actions.** Use the panel cue when an overlay opens and Back on a real return. Target cycling plays at most one quiet tick per deliberate press when the focus changes. Opening an action menu gets one cue. Newly discovered actions, automatic selection repair, cache fills and settling of the progressive menu stay silent. A selected direction acknowledges input once; any door, footstep or other world cue comes from the confirmed turn.
- **Word picker and keyboard.** Reuse Focus for real cursor moves, Confirm for a word added, and Back when returning from the word list or exiting the picker. Erase plays a quiet tick only if a word or character was removed. Play Send once when a nonempty command is accepted. Filling the six-word limit, redrawing its wrapped preview, moving at a boundary and holding a directional button do not play sounds.
- **Reading, hints and map.** A real page change gets one Page cue as an audition setting. A new hint reveal gets its distinct cue only after the hint step advances. Map panning stays quiet, with a quiet Focus cue for an explicit selected-node change. Preserve silence for helper refreshes and screen redraws.
- **Pause and recovery.** Opening or dismissing pause uses the panel or Back cue. A save or a confirmed restore reports success only when it completes. Canceling a restore or return-to-title dialog plays Back. A rejected operation keeps its text feedback and may play Error once. A recovered interpreter fault must not sound like a successful action.
- **Repeat and arbitration.** Carry button-down and held-repeat input separately from src/trilogy.c's main loop to the UI event layer. Use the actual change in screen, row, word count, page index or dialog state as the trigger. Capture this around the responsible handler, before rendering. Emit at most one UI cue per input dispatch. Start with a 70 ms minimum spacing for low-priority ticks and discard those ticks whenever a story cue owns the effect lane. Save, error and hint-reveal feedback can outrank a tick. Never delay input or a story turn to wait for audio.

For a first pass, ship Focus, Confirm, Back, Panel, Error and Save/Restore. Audition Page, Hint Reveal and settings sounds after checking real use on the GBA. A silent option for the entire UI or individual optional cue families can be evaluated after the basic music and SFX toggles.

## Code and asset placement

| Location | Responsibility |
| --- | --- |
| src/audio.h and src/audio.c | Audio IDs and API, one-shot priority, loop selection and independent music/SFX controls. Expose event IDs to host tests. |
| src/audio_gba.c, src/start.S and src/video.c | Own sound registers, DMA, timer ownership, startup and shutdown. If using interrupts, install and test the handler and stack before enabling IRQs. Video currently disables interrupts at initialization. |
| src/trilogy.c | Initialize audio after video startup. Send UI cues at valid input transitions. At send_command, capture only the relevant before-state. At complete_turn, resolve after recovery, scope refresh and ending detection. Clear pending cues at restore, restart and launcher return. |
| src/audio_story.c | Classify chapter-scoped events using tracked object parents and attributes, rooms, existing visual state, and specific response text when necessary. Resolve both typed and menu-built commands through the same rules. |
| src/interaction.c and src/zmachine.c | Keep action/menu/path probes and VM text callbacks silent. Failed turns retain their text feedback and can emit a distinct error cue from the UI. |
| assets/audio/, tools/audio_assets.py and Makefile | Create a provenance and cue manifest, convert approved audio offline, and generate aligned sample data plus ROM metadata as deterministic build inputs. Link into TRILOGY and supply host stubs for QA. |
| tests/button_replay_test.c and qa/mgba-room-gallery/ | Assert cue IDs and counts in replays, capture playback from known checkpoints, and benchmark menu timing with audio active. |

### Playback prototype

The [prototype and mGBA measurements](../../audits/audio-prototype-benchmarks.md) cover two simultaneous DMA channels on 24 existing menu cases. The slowest menu took 163 frames with or without sound. Final action lists matched, and the largest per-menu increase was one frame. The test added 16 EWRAM bytes to the instrumented control. Hardware listening and production-proof buffer boundaries remain open. A follow-up bounded FIFO experiment recorded zero late refills in 77,831 interrupts when the benchmark sliced both renderer and interpreter DMA3 copies. The slowest of the 24 menus settled in 2.81 seconds and all action lists matched. Use the IRQ and sliced-copy variant as the next integration baseline after physical-hardware checks.

- Prototype one Direct Sound FIFO for music and one for a single effect, both routed as mono. Evaluate DMA1/2 for the FIFOs. Keep DMA3 for video and VM copies. Evaluate Timer 0 as a shared sample clock and Timer 1 for scheduling sample boundaries. Timer 2 remains reserved for the primary-menu budget. Existing profile builds use Timers 0 and 1. Separate that instrumentation from audio-enabled builds and compare both using emulated frame counts. [GBA Direct Sound documentation](https://github.com/gbadev-org/gbadoc/blob/main/content/audio/directsound.md)
- Start near 12 kHz signed 8-bit PCM. Verify aligned ROM streaming, FIFO prefetch, boundary timing, and interrupt behavior before depending on this approach. Store actual length independently of aligned and guard-padded length. Stop or rewind DMA before it can fetch beyond a sample allocation. Use silence guards for one-shots and safe read-ahead at loops. If buffering is required, establish RAM and IRQ-stack headroom before adding it. A compact sequenced music track with sampled effects is the fallback if PCM streaming does not meet the budget.
- The 80 effects total 48.64 seconds, about 584 kB at 12 kHz before alignment and padding. Five 30-second loops would add about 1.8 MB with the same format. Measure the actual imported cues, the final ROM, and both RAM regions. Do not import the full upstream ZIP into the ROM. Prototype startup, mute, loop points, restart, and shutdown, including restart after the fatal story-error screen.
- Trim and resample approved sources offline and keep level and trim information in the manifest. Preserve each effect's transient and leave headroom for the two lanes together. Add an Audio submenu under Pause with independent Music and Sound Effects rows. Up and Down select a row. Left and Right change Off, Low, and High without wrapping. Both default to Low in the prototype. Music changes take effect without restarting the loop. Turning effects off clears the current sound and any pending effects. The trilogy writes both volume levels immediately to one validated byte at the end of SRAM, outside the six chapter save banks. The settings apply to every chapter and load before title playback. Older saves with no valid preference byte use Low for both.

### When cues play

- Use the menu/UI trigger table above for immediate feedback. Keep UI sounds independent of story cue selection.
- Use actual state changes for pickups, drops, doors, lighting and puzzle motion. If the outcome exists only in text, require a narrow phrase plus chapter and scene context. A command verb by itself is insufficient. Preserve explicit on-screen feedback for every gameplay event.
- Pick one main story sound per turn. Prioritize death, revival and completion, then unique story events, encounter reactions, material effects, and generic feedback. Suppress duplicate lower-priority sounds and avoid consuming the story RNG for variations. A refused action, an already-open door, a rolled-back turn, or a probe must not play a success cue. Restoration must not replay earlier discoveries.
- For missing coverage use physical foley and an explosion from [Kenney RPG Audio](https://kenney.nl/assets/rpg-audio) or [Delta12's RPG Sound Effect Pack](https://opengameart.org/content/rpg-sound-effect-pack). Compare the wet RPG effects against dedicated water foley. For longer river ambience, [Thimras's Park Ambiences](https://opengameart.org/content/park-ambiences) provides a source to trim and loop.

## RPG sound effects by source file

Verified against [rubberduck's CC0 release](https://opengameart.org/node/86018) and its [source ZIP](https://opengameart.org/sites/default/files/80-CC0-RPG-SFX_0.zip). ZIP SHA-256 is 1c2f06ff4e8563b5b8b745b23cf213c1474142a69bb82bd8f5e10d9b3f7a7bbd. Durations are measured before trimming. The assignments below are audition proposals based on the source categories and story events. The numbered takes still need listening tests. Record author, URL, license, hash and edits for each shipped file. The listed source pages mark their assets CC0.

**Core** files are first-pass candidates, including alternates for the same event. **Expansion** files are for additional confirmed events. **Reserve** files overlap other choices or need identification by ear. Use the best candidate for each event and keep the rest available for variations or later scenes.

| Source file | Seconds | Phase | Where | Trigger and audition note |
| --- | ---: | --- | --- | --- |
| blade_01.ogg | 0.29 | Core | Zork I troll fight | A confirmed sword hit on the troll. Use the short metallic impact with the hit, once per turn. |
| blade_02.ogg | 0.31 | Expansion | Zork I thief fight | A confirmed knife or sword exchange with the thief. Audition as the second blade texture. |
| blade_03.ogg | 0.40 | Expansion | Zork III hooded figure | The strike that wounds or defeats the hooded figure. Let any defeat cue take priority. |
| book_01.ogg | 0.72 | Core | Zork I black book | First successful read of the Cyclops clue. Play when the clue is recorded. |
| book_02.ogg | 0.88 | Expansion | Zork I ZORK owner's manual | First successful read of the manual. Keep repeat reads quiet. |
| book_03.ogg | 1.22 | Expansion | Zork II colored books | First successful read of a colored book in the bank. Share this cue across the set. |
| book_04.ogg | 1.15 | Expansion | Zork III very ancient book | First successful read of the ancient book. Audition it at normal reading volume. |
| chain_01.ogg | 0.51 | Core | Zork I grate | Latch or chain texture when the grating actually opens. Compare against the lock sounds before choosing. |
| chain_02.ogg | 0.49 | Expansion | Zork II dog collar | The collar fastens on Cerberus. Play once at the completed action. |
| chain_03.ogg | 0.93 | Expansion | Zork II balloon tether | The tether becomes attached or is released. Use if it reads as rigging at handheld volume. |
| creature_die_01.ogg | 1.06 | Expansion | Zork I troll | Confirmed troll defeat. Suppress the blade cue on the same turn. |
| creature_hurt_01.ogg | 0.62 | Expansion | Zork I troll or thief | Player takes a story-confirmed hit. Use only if distinct from the weapon cue. |
| creature_hurt_02.ogg | 0.68 | Expansion | Zork III hooded figure | The figure enters its wounded state. Keep it separate from the player's injury cue. |
| creature_misc_01.ogg | 0.26 | Expansion | Zork I Cyclops | First angry response to an actual encounter. Keep later threats quiet. |
| creature_misc_02.ogg | 0.19 | Expansion | Zork I Cyclops | The Cyclops starts sleeping after the food and drink solution, if the clip reads as a breath or settling sound. |
| creature_misc_03.ogg | 0.64 | Expansion | Zork I bat | The bat grabs the player and carries them away. Favor a brief texture over a long voice. |
| creature_misc_04.ogg | 0.55 | Expansion | Zork I thief | First physical appearance or confirmed theft. Keep the cue subtle to avoid disclosing presence early. |
| creature_misc_05.ogg | 0.60 | Expansion | Zork II dragon | One audible reaction when the dragon starts following; use the roar variant for the later payoff. |
| creature_misc_06.ogg | 0.42 | Implemented | Zork I Entrance to Hades | The spirits flee after the confirmed ritual. |
| creature_misc_07.ogg | 0.35 | Expansion | Zork II demon | A secondary response to a consequential demon order. Avoid repeated barks or human-sounding speech. |
| creature_misc_08.ogg | 0.46 | Reserve | Alternate creature reaction | Use only if the clip conveys a distinct reaction that improves an existing encounter. |
| creature_monster_01.ogg | 0.26 | Core | Zork I troll | First confirmed appearance while alive and visible. |
| creature_monster_02.ogg | 0.24 | Expansion | Zork I grue | Confirmed grue attack only. Death takes priority if both would play. |
| creature_monster_03.ogg | 0.99 | Expansion | Zork II demon | The demon manifests in the Pentagram Room. Compare with the magic cue and choose one. |
| creature_monster_04.ogg | 0.72 | Expansion | Zork II Cerberus | First confirmed confrontation. Favor a clip that reads like an animal. |
| creature_roar_01.ogg | 0.64 | Core | Zork II dragon | The dragon reacts strongly during the confrontation. Confirm the scene and live dragon first. |
| creature_roar_02.ogg | 1.04 | Expansion | Zork I Cyclops | The Cyclops flees after the accepted name. Use only if the voice fits the exit. |
| creature_roar_03.ogg | 1.16 | Reserve | Cerberus alternate | Audition as a bark or growl replacement; one sound per reaction. |
| creature_slime_01.ogg | 0.67 | Expansion | Zork II goo and wet rooms | A soft wet texture for successful wading or entering a pool, if the source reads as liquid. |
| creature_slime_02.ogg | 0.74 | Expansion | Zork III lake | An optional water-entry one-shot if it sounds like a splash. Compare with dedicated water recordings. |
| creature_slime_03.ogg | 0.48 | Expansion | Zork I maintenance leak | One wet sound at the first confirmed flooding change. Avoid repeated playback as water rises. |
| creature_slime_04.ogg | 0.62 | Reserve | Wet foley alternate | Keep for audition against the other wet clips. No invented creature encounter. |
| item_coins_01.ogg | 0.41 | Core | Zork I bag of coins | Successful pickup or deposit of the bag of coins. Select one cue for the transfer. |
| item_coins_02.ogg | 0.62 | Core | Zork II place mat | The rusty key actually falls from the mat. Compare with metal_01 and choose the cleaner clink. |
| item_coins_03.ogg | 0.48 | Expansion | Zork II Bank of Zork | The player successfully takes or hands over the priceless zorkmid. |
| item_coins_04.ogg | 1.61 | Expansion | Zork I treasure case | A significant treasure is successfully deposited, if this reads as a richer deposit cue. |
| item_gem_01.ogg | 0.25 | Core | Zork II crystal spheres | First successful pickup of a sphere. Share across colors. |
| item_gem_02.ogg | 0.20 | Expansion | Zork II sphere stands | A sphere is successfully placed in a stand. Use the fusion cue if the same turn fuses the spheres. |
| item_gem_03.ogg | 0.29 | Expansion | Zork I jewel-encrusted egg | Successful pickup of the intact egg. Prefer a quiet accent. |
| item_gem_04.ogg | 0.59 | Expansion | Zork III Crown Jewels | A successful treasure pickup in the Jewel Room. Audition as the distinct rare-find cue. |
| item_misc_01.ogg | 0.41 | Core | All chapters | Default successful pickup when no material-specific cue applies. |
| item_misc_02.ogg | 0.44 | Core | All chapters | Default successful drop when no material-specific cue applies. One cue for a bulk turn. |
| item_misc_03.ogg | 0.34 | Expansion | Zork II teapot or bottle | Confirmed container pickup or filling; keep it only if the clip sounds appropriate. |
| item_misc_04.ogg | 0.38 | Expansion | Zork III vial | Taking the vial or opening it. Match the sound to the clip after audition and play it for one of those events. |
| item_misc_05.ogg | 0.39 | Expansion | Zork II cloth bag | Transfer of the bag or its contents, if the clip reads as cloth. |
| item_misc_06.ogg | 0.72 | Expansion | Zork I tool retrieval | Successful pickup of a wrench or screwdriver. Audition as an alternative to the generic pickup. |
| item_stone_01.ogg | 0.73 | Expansion | Zork III Royal Puzzle | A confirmed small stone contact, if distinguishable from the main wall slide. |
| item_stone_02.ogg | 0.30 | Expansion | Zork II sphere stands | Stone contact on a successful placement if gem_02 does not fit. |
| item_stone_03.ogg | 0.39 | Expansion | Zork III cliff | A brief stone sound for a narrated rockfall or debris shift. |
| item_stone_04.ogg | 0.30 | Expansion | Zork I dam and masonry | A confirmed impact on a movable stone object. Keep normal exploration quiet. |
| item_wood_01.ogg | 0.54 | Expansion | Zork I inventory | Successful placement of a wooden object into an appropriate container. |
| item_wood_02.ogg | 0.26 | Expansion | Zork II violin | Successful pickup or transfer of the violin. Use a restrained wood hit. |
| item_wood_03.ogg | 0.33 | Expansion | Zork III cliff chest | The chest lands or is handed up. Avoid playing it on a refused attempt. |
| lock_01.ogg | 0.41 | Core | All chapters | A lock actually unlocks. Use a separate cue for locking. |
| lock_02.ogg | 0.40 | Core | All chapters | A lock actually locks. Record the lock state where the story uses a separate flag. |
| lock_03.ogg | 0.34 | Expansion | Zork II keyhole puzzle | The key is dislodged from the keyhole onto the hidden mat. Avoid making this audible until the story reveals that a key fell. |
| metal_01.ogg | 0.58 | Core | All chapters | The short metal cue for a key hitting the floor; audition against item_coins_02 for the place mat. |
| metal_02.ogg | 0.56 | Expansion | Zork III prison cell | A bronze or cell door moves successfully, if this has suitable weight. |
| metal_03.ogg | 0.43 | Expansion | Zork I dam and maintenance | A bolt, tool, or switch materially changes state. Compare against lock_01 for clarity. |
| misc_01.ogg | 0.34 | Reserve | Unassigned | Identify the recording by ear before assigning a story event. |
| misc_02.ogg | 0.54 | Reserve | Unassigned | Audition for a subtle mechanism or movement cue after material-specific sounds. |
| misc_03.ogg | 0.24 | Reserve | Unassigned | Keep as an alternate for an existing event if the recording fits. |
| spell_01.ogg | 0.63 | Core | Zork II Wizard | A successfully activated wand spell. Suppress failed, ignored, and recharging attempts. |
| spell_02.ogg | 0.55 | Core | Zork II sphere fusion or Zork III mirror | Choose the best fit after audition. Play on the confirmed fusion or mirror mechanism event, whichever gets this cue. |
| spell_fire_01.ogg | 1.06 | Core | All chapters | A match successfully lights. Trim to the brief ignition. |
| spell_fire_02.ogg | 1.07 | Expansion | Zork I candles | Candles actually catch during the rite. Avoid replay if already burning. |
| spell_fire_03.ogg | 1.93 | Expansion | Zork II balloon | Fuel catches and the receptacle starts burning. Use the larger ignition only for this state change. |
| spell_fire_04.ogg | 1.59 | Expansion | Zork I lantern or torch | Audition for a bright lighting accent. Use only on a source whose action and clip match. |
| spell_fire_05.ogg | 1.24 | Expansion | Zork II fire spell | A confirmed fire-like spell effect. Keep separate from a normal match strike. |
| spell_fire_06.ogg | 1.00 | Expansion | Zork II brick fuse | The fuse begins burning. The blast gets its own one-shot later. |
| spell_fire_07.ogg | 0.65 | Reserve | Large ignition alternate | Audition against the balloon and spell fire choices. Avoid a second clip on the same ignition. |
| stones_01.ogg | 0.68 | Core | Zork III Royal Puzzle | Short slide for a wall that actually moves. A blocked push stays quiet. |
| stones_02.ogg | 0.78 | Expansion | Zork III museum | An earthquake changes the accessible route or visible scene. |
| stones_03.ogg | 1.20 | Expansion | Zork III secret passage | The secret stone door actually opens. Reserve this cue for the discovery. |
| stones_04.ogg | 0.38 | Expansion | Zork II menhir | The demon moves the menhir. Use a heavier scrape than an ordinary puzzle wall. |
| wood_01.ogg | 0.24 | Core | Zork I trap door | Successful wooden trap door opening or closing, depending on the audition. |
| wood_02.ogg | 0.19 | Core | All chapters | Ordinary door movement of the opposite direction to wood_01, if the texture fits. |
| wood_03.ogg | 0.30 | Expansion | Zork I small mailbox | The mailbox lid opens. Prefer a muted latch if the wood effect reads too large. |
| wood_04.ogg | 0.65 | Expansion | Zork III wooden mirror panel | A confirmed panel motion. Reserve the stronger mechanical cue for the panel that actually opens. |
| wood_05.ogg | 0.39 | Expansion | Zork II or III chest | Use on a successful first opening of a wooden chest. Choose a distinct effect from the ordinary door. |

## Delivery and verification

The current cue set includes the balloon wreck, visible thief encounters and narrated thefts, cliff rockfall, and target and map-node feedback. Held D-pad movement stays quiet and fresh navigation ticks are spaced by about 70 ms. Restore and restart clear old one-shots even when the room uses the same music track. The remaining release checks are the integrated ROM listening pass and the audio-on versus muted mGBA benchmark.

The opening cue now covers Pause, Bag, Map, Hints, Nearby, and Paths when opened from Room Actions. The direct D-pad shortcut to Paths uses the navigation tick. Moving or changing a digit in a dial uses the same tick. Actual volume changes play feedback while effects are enabled, and a rejected keyboard submission uses the error cue. B menu returns use Back 004. A continues to use Select 006 for ordinary confirmation.

The [shipped asset manifest](../../../assets/audio/manifest.tsv) records the source and ROM data for every clip. The [asset credits and conversion notes](../../../assets/audio/README.md) document the sample format, edits, and source attribution.

The river and rapids share a running-water loop. The filled Zork I reservoir and Zork III lake use a gentler lapping loop. Draining the reservoir returns its basin rooms to the exploration bed. Zork II's pool evaporation plays a one-shot hiss when the story clears the water.

The White House kitchen, living room, and attic share the quiet keys of Sunset Walk. Zork II uses a low rumble around the dormant volcano and wind while the player is aboard the balloon in flight. Zork III uses Searching in the Technology Museum and its entrances across their story states.

Confirmed balloon takeoff and touchdown have separate wicker cues. The Carousel Room uses one mechanical whir for narrated rotation regardless of which exit the story chooses. The prison cell door and the thief's defeat each have their own effects.

Zork I uses a wind-and-drip recording in the lit mine and a dedicated waterfall recording at Aragain Falls. Zork II uses Quantum Stone in the bank and Ancient Mysteries in the Wizard's rooms. A chain winch cues movement of the Zork I mine basket, an aerosol recording cues successful repellent use in Zork II and III, and a wooden clack cues the Royal Puzzle ladder exit.

The Bank theme includes the teller rooms and Chairman's Office. The Beam and Button rooms share the mirror bed, and the aqueduct and water slide reuse running water. Dedicated loops distinguish the Zork I maze, Zork II Oddly-angled Rooms and Machine Room complex, and the Zork III Royal Puzzle, lake dive, and Flathead Ocean. Confirmed dive, resurfacing, diamond-machine operation, and trophy-case deposits each have their own cue.

The dam interior uses machinery ambience. The well uses running water, and the pool and aquarium use still water while intact. A separate cavern loop covers the ice and lava route. The Crystal Grotto, Jewel Room eras, and Royal Hall share a royal theme. The Endless Stair has its own loop, including after revival. The solid rainbow has a glass shimmer, the glacier finale combines the dragon, steam, and rushing water, and an intensifying sword glow plays a quiet warning when no higher-priority story cue is due.

The Parapet and both prison overlooks share a quiet fire loop. A confirmed sundial position change plays a ratchet, and a confirmed button press plays a separate click. Canyon View, Rocky Ledge, Deep Canyon, and both Chasm overlooks share wind. Canyon Bottom uses running water for the waterfall runoff.

The Gallery, Studio, Library, and Tea Room reuse the furnished-room theme. The Great Door and Engravings Room extend the mirror zone, High Arch uses running water, and the Zork II Barrow uses the royal theme. The Zork III Treasury ending plays its victory cue against silence. Reviewed ordinary caves and passages have explicit exploration assignments.

Zork I uses a subdued encounter loop for the awake Cyclops and visible, conscious Troll and Thief. When the encounter ends or the player leaves, the room's normal track returns. Darkness retains its own loop, and arrival, injury, and defeat effects still play over the selected background.

Every room shown lit in the gallery now has an explicit room assignment or a dedicated story rule. The extended coverage includes the mine approach, ravine and ford, quarry and riddle chamber, museum side rooms, and Room 8. Ordinary passages and the Grating Room use the cave track, the Loud Room follows its roar and silence rule, and the Treasury's ending retains silence under its victory cue.

The room map also covers the remaining rooms in the bundled story object tables, including the alternate prison and Guardian rooms, the Zork III mine, and gallery rooms captured only in darkness. Darkness takes precedence over their assigned lit tracks.

The December 1 mGBA 0.10.5 trace used the production ROM at West of House. Opening and leaving Pause, Map, and Hints started three panel cues, three Back cues, and eight navigation ticks. A held direction moved twice and started one tick. The forest sample cursor advanced continuously over 2,961 inspected frames, including one normal wrap. A separate IRQ check queued a second tick during the cooldown and a third after it expired. The first was discarded and the later request played. This trace checked playback state.

A follow-up mGBA 0.10.5 benchmark used the current trilogy code with temporary timing and FIFO counters. All 25 sampled primary menus offered the same ordered actions with both channels muted and with room audio plus a confirmation cue. The slowest first selectable action took eight GBA frames in both runs. The median and worst settlement were 129 and 168 frames in both runs. The largest increase for any individual menu was one frame. The Gazebo place mat settled in 91 frames, and the Wizard's trophy cabinet in the Trophy Room settled in 168 frames. The audible run recorded 25 confirmation starts and zero late flags in 38,868 refills. The muted run recorded zero late flags in 38,854 refills. A direct lookup of the remote cabinet proxy in the Pentagram Room was excluded from the sample because that object is offered through demon orders there.

In the same verification build, the five-second Machine Room loop advanced continuously across 380 inspected frames, including its wrap and a trip into and back from Pause. Pause and Back each started one effect, and no refill was flagged late.

The full sweep ran all 2,562 audited checkpoints twice with the mGBA 0.10.5 core and the same instrumented trilogy ROM. The standalone runner matched the GUI on the first 20 cases. Menus settled in a median of 71 frames and at most 165 frames with sound on or muted. The slowest first action took 58 frames, and the largest increase in full settlement with audio enabled was five frames. Ordered action hashes matched for every pair. The audible run started 2,562 confirmation effects and flagged zero late refills in 2,407,189 interrupts. The muted run kept the audio interrupt active with output disabled.

Checkpoint loading was timed separately. Thirteen checkpoints took more than five seconds to become ready in each mode, with a maximum of 383 frames. Final row counts differed from the archived expectations for 293 cases, with identical differences in both audio modes. The sweep verifies parity between the audio settings. The archived action counts and listening on a physical GBA still require separate verification.

The restore follow-up found that object visibility checks ran inventory normalization after each parser probe. Switching those checks to the existing reply-only probe reduced the maximum restore from 383 to 261 frames. All 2,562 cases restored under five seconds in both audio modes. Ordered action hashes matched the pre-change sweep in all cases, the slowest menu still settled in 165 frames, and neither run reported late refills.

1. **Audition and freeze the first asset list.** Compare music at reading volume and audition effects on headphones and a GBA speaker. Start with a title cue, underground and forest loops, confirm/back, pickup, latch, stone motion, spell and a chapter ending. Use the inventory above to audition the rest by family.
2. **Prove playback in a minimal ROM.** Use one loop and one effect. Exercise startup, mute, stop, loop wrap, preemption, DMA guards and any IRQ acknowledgment. Capture linker maps and check for underruns during menu probing before importing more assets.
3. **Integrate zones and generic cues.** Wire the trilogy API, room-zone table, transitions and settings. Confirm that effects do not retrigger on redraw or page changes. Keep the first integration independent of any save-format change.
4. **Add state-confirmed cues in batches.** First cover pickup, doors, the mat key, wall motion, ignition and a chapter ending. Follow with weapons, books, treasure classes, creatures and spells across the trilogy. Pair each event with positive and negative checkpoint replays. Use the actual effect only after checking that it fits the source recording.
5. **Run regression and hardware listening passes.** Run the full build, button replays, gallery checks, action-profile tests and ROM checks. Assert no changes to commands, story randomness or action lists. Check clipping, loop clicks, repetition, mute behavior, and sound when a failed turn rolls back. Test a six-word command, a blocked page change, a held D-pad traversal and an action menu that finishes while a different screen is open. Assert the exact UI cue count and that a room overlay leaves the music position intact.
6. **Measure both menu clocks.** Repeat the 24-case mGBA menu benchmark, including the place mat and wizard's trophy cabinet, with audio muted and with music plus an effect active. Track first selectable action, final settle, and audio underruns. Investigate measurable regressions and repeat the full audited sweep before release. Keep the five-second settlement target.

### Acceptance cases

| Case | Expected behavior |
| --- | --- |
| Zork II place mat | The first successful pull plays one key-fall cue. Menu probes and subsequent pulls stay quiet. |
| Zork III Royal Puzzle | A successful push plays a scrape. Blocked pushes and restoring an earlier puzzle state stay quiet. |
| Zork I black book | The first confirmed read may play a page turn. Repeat reads and menu previews stay quiet. The clue remains readable with sound off. |
| Zork II balloon | Ignition, tether change, and wreck are distinct events. Looking again does not replay them. |
| Zork III Guardians | Death and revival have separate one-shots. Reopening a saved state does not repeat them. |
| Zork I failed DROP ALL | The error cue may play once. No drop effect or inventory change. |
| Restore, restart and launcher return | Discard pending one-shots, stop the old playback, and choose music for the current screen or room. |
| Pause, map, hints and held D-pad | The music loop stays stable. Repeated input and speculative actions stay quiet. |
