# GBA audio prototype benchmarks

These mGBA measurements come from the experiments that preceded the trilogy's current audio engine. The standalone audition ROM used two seconds of Wolfgang_'s cave loop and a Kenney UI click to exercise loop boundaries and simultaneous playback.

## Source level matching

The prototype converter measured active RMS after decoding, downmixing and resampling. It measured samples within 20 dB of each clip's peak and applied one gain to the entire clip. Targets were −22 dBFS active RMS for music and −19 dBFS for effects, with a −9 dBFS peak cap before 8-bit quantization. The converter reported the input level, gain, output level and peak.

For the music audition, passes over the proposed excerpt lengths measured source levels from −45.5 to −9.8 dBFS active RMS. Four landed at −22 dBFS. Forest Ambience reached −23.7 dBFS because of peak headroom.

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

Start scheduled a 60-frame interruption to audio servicing within roughly 200 ms of the loop boundary. A status line reported whether the loop resumed. The mGBA input script verified nine checks, grouped below.

| Check | Result |
| --- | --- |
| One-second delay across the seam | Loop restart recorded |
| Effects disabled | A did not start a click |
| Rapid clicks | Both started and the replacement stopped normally |
| Music muted and restored | Effects kept their gain and output routing |
| Effects raised to High | Music routing and Low gain were preserved |
| Effects lowered to Off mid-click | Active click stopped |
| Emulator reset | Both levels returned to Low |

The two rapid-click assertions and two music mute/resume assertions were checked separately. The 60-frame stall fit within the two-second guard. The test covered recovery from that stall in mGBA.

Offline audition captures compared level-matched Stage Select, Forest Ambience and Cave excerpts at Low and High. Both UI clips used identical music and confirm/back timings. One added quiet focus ticks on deliberate page and word-entry actions. This pass left GBA speaker balance and live navigation for later testing.

## Findings from the prototype

The prototype used two simultaneous DMA lanes, polled for sample boundaries, and relied on two-second read-ahead guards. It needed regular servicing, so longer pauses such as fatal-screen waits still needed a production solution. The audition ROM offered independent session-level Music and Effects controls with Off, Low, and High settings.

## Bounded FIFO refill benchmark

The refill experiment wrote bounded ROM samples directly to both sound FIFOs using one Timer 1 interrupt per 16 samples. It wrapped music at its aligned end, wrote zero after an effect finished, and re-primed both channels after a late refill. This design removed the repeating sound DMA and two-second guards. Timer 3 measured refill gaps, and the late counter flagged intervals over about 2.08 ms at the 12 kHz test rate. [Direct Sound FIFO behavior](https://mgba-emu.github.io/gbatek/#gba-sound-channel-a-and-b---dma-sound)

Tested in mGBA with 24 matched menu cases, one music loop, and a click at each menu opening. The first two audio experiments differed in more than one way: the renderer-only variant also resynchronized the refill timer after late service. The final variant retained that resynchronization and limited both renderer and interpreter DMA3 transfers to 512 words in the benchmark build.

| Build | Median first action | Median settled | Slowest settled | Late refill flags |
| --- | ---: | ---: | ---: | ---: |
| Silent control | 7 frames | 124.5 frames | 163 frames | — |
| IRQ with existing DMA3 copies | 8 frames | 128 frames | 168 frames | 2,489 / 75,427 |
| IRQ with sliced renderer copies | 8 frames | 128 frames | 168 frames | 2,187 / 75,573 |
| IRQ with sliced renderer and interpreter copies | 8 frames | 129 frames | 168 frames | 0 / 77,831 |

All 24 final action lists matched the silent control in every variant. The final IRQ build started 24 clicks and crossed 39 loop boundaries. Its largest per-menu increase was eight frames, about 134 ms. The slowest settlement was 2.81 seconds. The sliced DMA3 code was applied only in the benchmark checkout. At the end of this experiment, physical audio, BIOS and interrupt stack behavior, recovery with interrupts masked, shutdown, and the full menu sweep still needed verification.
