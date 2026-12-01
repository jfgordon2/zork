# Trilogy audio sources

The build embeds these mono signed 8-bit PCM files directly. They are sampled at 12 kHz and padded with zeroes to four-byte boundaries. The [asset manifest](manifest.tsv) records every shipped file, including upstream and PCM SHA-256 hashes, source sample rate and trim, loop bounds, edits, measured gain, and output levels.

## Working from a source file

1. Verify the upstream file against the manifest. Decode it with `ffmpeg -ss START -i SOURCE -t SECONDS -ac 1 -ar 12000 -f f32le -`. Use the manifest's resampled sample count divided by 12,000 for the duration.
2. For a crossfaded loop, blend the final overlap into the first overlap with a linear ramp from tail to head, then remove the final overlap. Loop bounds are zero-based with an exclusive end.
3. Use the [prototype converter](../../qa/audio-prototype/build.py) for the fixed-gain and quantization method. It measures active RMS above 10% of peak amplitude, applies one gain with a −9 dBFS peak limit, then rounds samples on a ±127 scale. Apply the listed linear tail fade to one-shots that specify one and pad with zeroes.
4. Compare the result with the shipped PCM hash and check the loudness and loop seam. The gain column is measured from the shipped render and rounded to 0.01 dB. Use the checked-in PCM as the reference when the rounded gain or decoder produces a different result.

To regenerate the synthesized and layered sounds, run `python3 tools/render_audio_synthesis.py OUTPUT_DIRECTORY` from the repository root. The renderer uses deterministic synthesis and the shipped mirror scrape for the debris layer. The manifest lists that layer’s upstream ingredient and hash.

## Credits

| File | Source | License |
| --- | --- | --- |
| title.pcm | Juhani Junkala, Stage Select from [Chiptune Adventures](https://opengameart.org/content/4-chiptunes-adventure) | CC0 |
| cave.pcm | Wolfgang_, [8-Bit Cave Loop](https://opengameart.org/content/8-bit-cave-loop) | CC0 |
| forest.pcm | TinyWorlds, [Forest Ambience](https://opengameart.org/content/forest-ambience) | CC0 |
| ominous.pcm | TinyWorlds, [Deep Humidity](https://opengameart.org/content/deep-humidity) | CC0 |
| mirror.pcm | congusbongus, [Cathedral in the Forest](https://opengameart.org/content/cathedral-in-the-forest-ambient-loop) | CC0 |
| click.pcm | Kenney, select_006 from [Interface Sounds](https://opengameart.org/content/interface-sounds) | CC0 |
| back.pcm | Kenney, back_004 from Interface Sounds | CC0 |
| tick.pcm | Kenney, tick_001 from [Interface Sounds](https://opengameart.org/content/interface-sounds), normalized 8 dB below the confirmation cue | CC0 |
| roar.pcm | Original synthesized four-second loop of filtered noise with a 100 ms crossfade | Project asset |
| echo.pcm | Original synthesized 750 ms cavern resonance with decaying repeats | Project asset |
| pickup.pcm | rubberduck, item_misc_01 from the [80 CC0 RPG Sound Effects](https://opengameart.org/node/86018) | CC0 |
| latch.pcm | rubberduck, lock_01 from the same pack | CC0 |
| mat.pcm | rubberduck, item_coins_01 from the same pack | CC0 |
| wall.pcm | rubberduck, stones_01 from the same pack | CC0 |
| ignition.pcm | rubberduck, spell_fire_01 from the same pack | CC0 |
| victory.pcm | Wolfgang_, opening 2.65 seconds of [8-Bit Victory Loop](https://opengameart.org/content/8-bit-victory-loop), with a short fade | CC0 |
| book.pcm | rubberduck, book_01 from the RPG pack | CC0 |
| cyclops_sleep.pcm | rubberduck, creature_misc_02 from the RPG pack | CC0 |
| cyclops_flee.pcm | rubberduck, creature_roar_02 from the RPG pack | CC0 |
| bat.pcm | rubberduck, creature_misc_03 from the RPG pack | CC0 |
| glass.pcm | Kenney, glass_001 from [Interface Sounds](https://opengameart.org/content/interface-sounds) | CC0 |
| troll_hit.pcm | rubberduck, blade_01 from the RPG pack | CC0 |
| troll_defeat.pcm | rubberduck, creature_die_01 from the RPG pack | CC0 |
| dragon.pcm | rubberduck, creature_roar_01 from the RPG pack | CC0 |
| death.pcm | Original synthesized descending three-note cue | Project asset |
| revival.pcm | Original synthesized ascending three-note cue | Project asset |
| dam.pcm | rubberduck, metal_03 from the RPG pack | CC0 |
| leak.pcm | rubberduck, creature_slime_03 from the RPG pack | CC0 |
| spell.pcm | rubberduck, spell_01 from the RPG pack | CC0 |
| blast.pcm | Original synthesized half-second filtered-noise blast | Project asset |
| well.pcm | rubberduck, chain_03 from the RPG pack | CC0 |
| beam.pcm | rubberduck, spell_02 from the RPG pack | CC0 |
| mirror_rotate.pcm | rubberduck, stones_02 from the RPG pack | CC0 |
| demon.pcm | rubberduck, creature_monster_03 from the RPG pack | CC0 |
| tether.pcm | rubberduck, chain_01 from the RPG pack | CC0 |
| collar.pcm | rubberduck, chain_02 from the RPG pack | CC0 |
| fusion.pcm | Original synthesized rising harmonic tone | Project asset |
| banish.pcm | rubberduck, creature_misc_06 from the RPG pack | CC0 |
| lake.pcm | rubberduck, creature_slime_02 from the RPG pack | CC0 |
| slide.pcm | rubberduck, stones_03 from the RPG pack | CC0 |
| hood_hit.pcm | rubberduck, creature_hurt_02 from the RPG pack | CC0 |
| hood_reveal.pcm | Original synthesized descending harmonic tone | Project asset |
| cage.pcm | rubberduck, metal_02 from the RPG pack | CC0 |
| candles.pcm | rubberduck, spell_fire_02 from the RPG pack | CC0 |
| gnome.pcm | rubberduck, item_coins_04 from the RPG pack | CC0 |
| drop.pcm | rubberduck, item_misc_02 from the RPG pack | CC0 |
| gem.pcm | rubberduck, item_gem_01 from the RPG pack | CC0 |
| stand.pcm | rubberduck, item_gem_02 from the RPG pack | CC0 |
| lock.pcm | rubberduck, lock_02 from the RPG pack | CC0 |
| match.pcm | rubberduck, first 220 ms of spell_fire_01 from the RPG pack | CC0 |
| fuse.pcm | rubberduck, spell_fire_06 from the RPG pack | CC0 |
| lamp.pcm | Kenney, toggle_001 from [Interface Sounds](https://opengameart.org/content/interface-sounds) | CC0 |
| coins.pcm | rubberduck, item_coins_03 from the RPG pack | CC0 |
| egg.pcm | rubberduck, item_gem_03 from the RPG pack | CC0 |
| jewel.pcm | rubberduck, item_gem_04 from the RPG pack | CC0 |
| menhir.pcm | rubberduck, stones_04 from the RPG pack | CC0 |
| quake.pcm | rubberduck, stones_02 from the RPG pack layered with synthesized rumble | CC0 source |
| chest.pcm | rubberduck, item_wood_03 from the RPG pack | CC0 |
| time_travel.pcm | Original synthesized rising modulated tone | Project asset |
| knock.pcm | rubberduck, wood_02 from the RPG pack | CC0 |
| page.pcm | Kenney, select_001 from [Interface Sounds](https://opengameart.org/content/interface-sounds) | CC0 |
| hint.pcm | Kenney, confirmation_001 from Interface Sounds | CC0 |
| saved.pcm | Kenney, confirmation_002 from Interface Sounds | CC0 |
| error.pcm | Kenney, error_001 from Interface Sounds | CC0 |
| manual.pcm | rubberduck, book_02 from the RPG pack | CC0 |
| colored_book.pcm | rubberduck, book_03 from the RPG pack | CC0 |
| ancient_book.pcm | rubberduck, book_04 from the RPG pack | CC0 |
| troll_arrival.pcm | rubberduck, creature_monster_01 from the RPG pack | CC0 |
| thief_injury.pcm | rubberduck, creature_hurt_01 from the RPG pack | CC0 |
| dragon_pursuit.pcm | rubberduck, creature_misc_05 from the RPG pack | CC0 |
| riddle.pcm | Synthesized thunder layered with rubberduck’s stones_02 from the RPG pack | CC0 source |
| trap_door.pcm | rubberduck, wood_01 from the RPG pack | CC0 |
| mailbox.pcm | rubberduck, wood_03 from the RPG pack | CC0 |
| robot_machine.pcm | rubberduck, misc_02 from the RPG pack | CC0 |
| rope.pcm | Original synthesized rope scrape and knot impact | Project asset |
| secret.pcm | Original synthesized two-note discovery cue | Project asset |
| thief_hit.pcm | rubberduck, blade_02 from the RPG pack | CC0 |
| violin.pcm | rubberduck, item_wood_02 from the RPG pack | CC0 |
| tool.pcm | rubberduck, item_misc_06 from the RPG pack | CC0 |
| container.pcm | rubberduck, item_misc_03 from the RPG pack | CC0 |
| vial.pcm | rubberduck, item_misc_04 from the RPG pack | CC0 |
| cloth.pcm | rubberduck, item_misc_05 from the RPG pack | CC0 |
| cyclops_arrival.pcm | rubberduck, creature_misc_01 from the RPG pack | CC0 |
| cerberus_arrival.pcm | rubberduck, creature_monster_04 from the RPG pack | CC0 |
| fill.pcm | rubberduck, creature_slime_01 from the RPG pack | CC0 |
| drink.pcm | Original synthesized short gulp | Project asset |
| panel.pcm | Kenney, open_001 from [Interface Sounds](https://opengameart.org/content/interface-sounds) | CC0 |
| send.pcm | Kenney, confirmation_003 from Interface Sounds | CC0 |
| wreck.pcm | Original synthesized three-impact crash | Project asset |
| thief_arrival.pcm | rubberduck, creature_misc_04 from the RPG pack | CC0 |
| rockfall.pcm | rubberduck, item_stone_03 from the RPG pack | CC0 |
| water.pcm | Original synthesized river and reservoir ambience with a 500 ms loop crossfade | Project asset |
| pool_hiss.pcm | Original synthesized one-second steam hiss | Project asset |
| hades_bell.pcm | Original synthesized brass ring followed by a drop impact | Project asset |

The trophy-case deposit shares the coin flourish in `gnome.pcm`.
Both gnome payments, at the bank and in the volcano, use `gnome.pcm`.
The prison cell door shares the metal impact in `cage.pcm`.
The thief’s defeat shares the cue in `troll_defeat.pcm`.

The forest, ominous, and mirror beds use source sections starting at 0, 15, and 18 seconds, with lengths of 44.7, 36, and 42 seconds before a 250 ms loop crossfade. Their active RMS levels are approximately −23.7, −22, and −22 dBFS.
