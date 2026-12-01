# GBA audio playback prototype

This QA ROM plays a short excerpt of Wolfgang_'s cave loop. Press A to add a Kenney UI click over it. The soundtrack excerpt is deliberately two seconds long to exercise end handling repeatedly. Its cut point is for testing. The release ROMs do not link the prototype.

## Build

Use FFmpeg, Python 3 and the ARM GBA toolchain. Download the WAV from the cave loop page and extract the click from the Interface Sounds ZIP. Both creator pages list these sources as CC0. [Wolfgang_'s 8-Bit Cave Loop](https://opengameart.org/content/8-bit-cave-loop) · [Kenney Interface Sounds](https://opengameart.org/content/interface-sounds)

```sh
python3 qa/audio-prototype/build.py /path/to/8BitCave.wav /path/to/Audio/click_001.ogg
```

Open `build/audio-prototype/audio-prototype.gba` in mGBA. Both channels start at Low. Up raises Music and Down lowers it. Right raises Effects and Left lowers it. Either can be set to Off, Low or High. A plays the click when Effects is enabled, and a new press replaces an in-flight click. Hold A to check that it plays once. Turning Effects off stops a playing click. Music keeps its loop position while muted. Low and High use the two Direct Sound output gain settings. The generator places decoded mono PCM and guards in ROM and uses the existing startup and ROM header tools.

## Source level matching

The converter measures active RMS after decoding, downmixing and resampling. It excludes samples more than 20 dB below each clip's peak from that measurement, then applies one gain to the entire clip. Prototype targets are −22 dBFS active RMS for music and −19 dBFS for effects. Each clip is capped at −9 dBFS peak before 8-bit quantization. Peaks take priority if a clip cannot reach its target without limiting. A silent source stays silent. The converter prints the input level, gain, output level and peak.

For the music audition, passes over the proposed excerpt lengths measured source levels from −45.5 to −9.8 dBFS active RMS. Four landed at −22 dBFS. Forest Ambience reached −23.7 dBFS because of peak headroom. These are measured starting levels. Check the final loop edits back to back on the GBA speaker before committing the mix.

## Trilogy benchmark

The same playback code was also inserted into a temporary instrumented trilogy build. The benchmark started music at boot, requested a click as each primary-action menu opened, and compared the same 24 menu cases with a silent build. The cases include the Zork II place mat and wizard's trophy cabinet. Time is measured from the menu request in native GBA frames at approximately 59.73 frames per second.

| Measurement | Silent control | Music plus UI click |
| --- | ---: | ---: |
| Median first selectable action | 7 frames | 7 frames |
| Slowest first selectable action | 8 frames | 8 frames |
| Median full settlement | 124.5 frames | 125 frames |
| Slowest full settlement | 163 frames | 163 frames |
| Menus under five seconds | 24 of 24 | 24 of 24 |

All 24 final action lists matched exactly. The largest increase for any menu was one frame. The instrumented audio build recorded 24 click starts and 36 music wraps across the cases. Each click had stopped by the end of its case. An additional mGBA capture showed nonzero audio output and peaked at −14.3 dBFS. The capture can be used to audition the balance. A capture and cooldown counters alone do not verify an inaudible seam or handheld speaker quality.

Against the silent instrumented build, the audio test used 16 additional bytes of EWRAM, left 68 bytes below the EWRAM limit, and used the same IWRAM. It added 73,704 ROM bytes, mostly from the excerpt and two read-ahead guards. Timer 2 continued to measure the menu budget. The prototype used Timer 0 for sampling, Timer 1 for a cascaded sample count, and DMA1/2 for sound, leaving DMA3 with the renderer and VM.

## Follow-up checks

Start schedules a 60-frame interruption to audio servicing beginning within roughly 200 ms of the loop boundary. A status line reports whether the loop resumed. The mGBA input script verified all nine checks:

| Check | Result |
| --- | --- |
| One-second delay across the seam | Loop restart recorded |
| Effects disabled | A did not start a click |
| Rapid clicks | Both started and the replacement stopped normally |
| Music muted and restored | Effects kept their gain and output routing |
| Effects raised to High | Music routing and Low gain were preserved |
| Effects lowered to Off mid-click | Active click stopped |
| Emulator reset | Both levels returned to Low |

The two rapid-click assertions and two music mute/resume assertions were checked separately. The 60-frame stall was deliberately within the two-second guard. It verifies bounded recovery in mGBA; it does not establish safe DMA operation for an arbitrary pause or an inaudible seam.

The local audition files in `build/audio-prototype/` compare level-matched Stage Select, Forest Ambience and Cave excerpts at Low and High. The two UI clips use identical music and confirm/back timings. One adds quiet focus ticks on deliberate page and word-entry actions to make the density easy to compare. These are offline listening comparisons. The UI cue set and the perceptual mix on a GBA speaker still need a physical listening pass and a live-navigation trial.

## Implications for implementation

- Two simultaneous DMA lanes and audio-aware menu timing are feasible in this mGBA sample. Production playback still needs a verified sample-boundary strategy. The prototype polls for boundaries and depends on its two-second read-ahead guards. It needs regular servicing and provides no safe playback guarantee through a fatal-screen wait, interrupt stall or other long pause.
- Audition the actual title, forest and cave edits on hardware and check loop seams. Use the quiet click as a candidate, then compare confirm/back alone with an optional focus tick. Keep held repeat silent.
- Next wire a small event batch with explicit outcomes. Check the mat/key discovery, a blocked and a successful Royal Puzzle push, and balloon ignition before and after restore. Compare audio on/off on the full menu sweep once integration can play those effects.
- The audition ROM has independent session-level Music and Effects controls. The planned trilogy Audio submenu can reuse Off, Low and High. Defer persistence until SRAM placement and backwards compatibility are verified.

## Bounded FIFO refill benchmark

The experiment in [fifo_irq.c](fifo_irq.c) writes bounded ROM samples directly to both sound FIFOs using one Timer 1 interrupt per 16 samples. It wraps music at its aligned end, writes zero after an effect finishes, and re-primes both channels after a late refill. It does not use repeating sound DMA or the two-second guards. Timer 3 measures refill gaps; the late counter flags intervals over about 2.08 ms at the 12 kHz test rate. A flagged gap is a timing diagnostic rather than proof of an audible underrun. [Direct Sound FIFO behavior](https://mgba-emu.github.io/gbatek/#gba-sound-channel-a-and-b---dma-sound)

Tested in mGBA with 24 matched menu cases, one music loop, and a click at each menu opening. The first two audio experiments differed in more than one way: the renderer-only variant also resynchronized the refill timer after late service. The final variant retained that resynchronization and limited both renderer and interpreter DMA3 transfers to 512 words in the benchmark build.

| Build | Median first action | Median settled | Slowest settled | Late refill flags |
| --- | ---: | ---: | ---: | ---: |
| Silent control | 7 frames | 124.5 frames | 163 frames | — |
| IRQ with existing DMA3 copies | 8 frames | 128 frames | 168 frames | 2,489 / 75,427 |
| IRQ with sliced renderer copies | 8 frames | 128 frames | 168 frames | 2,187 / 75,573 |
| IRQ with sliced renderer and interpreter copies | 8 frames | 129 frames | 168 frames | 0 / 77,831 |

All 24 final action lists matched the silent control in every variant. The final IRQ build started 24 clicks and crossed 39 loop boundaries. Its largest per-menu increase was eight frames, about 134 ms. The slowest settlement was 2.81 seconds. These results cover the 24-case sample in mGBA. The sliced DMA3 code was applied only in the benchmark checkout. Physical audio, BIOS and interrupt stack behavior, recovery with interrupts masked, shutdown, and the full menu sweep remain release gates.
