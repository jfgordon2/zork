# Running story code and text from the cartridge (December 8, 2026)

The Z-machine keeps a full writable copy of the current story in EWRAM: 92,528 bytes,
sized to Zork II. Most of it never changes. This note records what the interpreter
actually reads, two ways to leave the unchanging part in ROM, and what each would cost.
Nothing here changes the game yet; it sets up the investigation.

## Story layout

Every story splits at two header addresses: static memory (header word 0x0E) and high
memory (header word 0x04).

| Story | Size | Below static (changes) | Below high (static tables) | Above high (code, text) |
|---|---:|---:|---:|---:|
| Zork I | 86,838 | 11,282 | 19,284 | 67,554 |
| Zork II | 92,524 | 11,767 | 19,820 | 72,704 |
| Zork III | 87,984 | 12,548 | 19,962 | 68,022 |

Below static memory: the header, globals, abbreviation table, object table, and every
property table (checked: the last property table in each story starts below static
memory). Between static and high memory: the dictionary and the story's constant tables.
Above high memory: routines, strings, and the abbreviation strings. The first instruction
is above high memory in all three stories. `storew` and `storeb` already refuse writes at
or above static memory.

## What the interpreter reads

`make memory-audit` plays the six winning routes through the button interface, including
the action-menu probes, with counters in the interpreter (`-DZ_MEMORY_AUDIT`):

| Measure | Count |
|---|---:|
| Instructions | 40,595,656 |
| Code bytes read in order | 118,318,480 (2.91 per instruction) |
| Jumps, calls, and returns | 12,324,395 (30.4% of instructions) |
| Text words decoded | 2,098,938 |
| `loadw`/`loadb`-style table reads below static | 12,135,256 |
| Table reads between static and high | 675,552 |
| Table reads above high | 5,962 |

Almost all of the traffic that would move is the program counter walking through code.
Table reads are dominated by dynamic memory, which stays in RAM either way.

## Cost of reading from ROM

The ROM runs with 3/1 wait states and prefetch (`src/video.c`). A random 8- or 16-bit ROM
read costs 4 cycles, a sequential one 2. Every EWRAM read costs 3.

Code bytes are fetched one at a time, with the interpreter's own work in between. So in
practice most story reads will be random accesses, not sequential ones. The audit reports
both bounds for the reads that would move: about 26% fewer cycles if they streamed, and
33% more if every read is random. The worst case comes to **about 3 extra cycles per
Z-machine instruction**. That is small next to the cost of decoding and dispatching an
instruction, but it has to be measured on the GBA before deciding.

## Two layouts

**A. Keep only dynamic memory in RAM (saves about 79.7 KB).** RAM holds 12,800 bytes.
Every table read, dictionary lookup, and `print_addr` must check which side of static
memory it falls on, because tables and the dictionary move to ROM. That puts a branch on
the busiest data path and touches the most code.

**B. Keep everything below high memory in RAM (saves about 72.5 KB). Recommended first.**
RAM holds 19,968 bytes, enough for the largest story's dynamic memory and static tables.
Tables, the dictionary, objects, and globals stay exactly where they are. Only the
program counter and text move to ROM:

- In `vendor/mojozork/mojozork.c`: `unpackAddress` (routines and `print_paddr` strings),
  the call and return offsets (`pc - story` and `story + pcoffset`), `logical_pc`, the
  starting PC, `print_addr`, abbreviation strings, and the bounds check in
  `decode_zscii`, which can then see text in either RAM (object names, which live in
  property tables) or ROM.
- In `src/zmachine.c`: `z_resume` and `z_load` (PC to and from an offset), the PC bounds
  check and trace in `z_run_counted`, the fatal-error report, the memory audit,
  `port_restart` (copy only the RAM part), and the `memory` array size.
- The 5,962 table reads above high memory need a ROM fallback in
  `get_virtualized_mem_ptr`. That branch is rare, so it costs little.
- Saves need no change. They store PC as an offset and diff dynamic memory against the
  original story, which is already in ROM.

B gives up about 7 KB compared with A and avoids nearly all of A's risk. A could follow
later if the static tables ever need to leave RAM too.

## Layout B results

Layout B is now the only layout. Commit 9a35f5a can still build the old one, which copies
the whole story to EWRAM, with `make STORY_IN_RAM=1`. The switch was removed when the
interpreter moved to IWRAM, because the old layout no longer fits.

- **Memory:** `__bss_end` moved from `0x0203e134` to `0x0202c5d0`, freeing 72,548 bytes
  of EWRAM. About 80 KB of EWRAM is now free in total.
- **Tests:** `make test` passes in both layouts. Two places read story bytes above high
  memory and needed changes:
  - The light meter's stage tables. They now read through the interpreter.
  - One test that patches code in RAM. It now patches the original image too.
- **Speed:** PROFILE builds time each story run with timer 2, at 65.536 kHz. Six
  action-menu builds ran in mGBA from the same saves in both layouts:

  | Action menu | Instructions | Story in RAM | Story in ROM | Slower |
  |---|---|---|---|---|
  | Zork I, Living Room lantern | 6,832 | 425.7 ms | 438.8 ms | 3.1% |
  | Zork I, treasure bag | 10,294 | 656.3 ms | 677.1 ms | 3.2% |
  | Zork II, gazebo teapot | 8,522 | 533.5 ms | 550.5 ms | 3.2% |
  | Zork III, gold in Technology Museum | 16,728 | 1,033.4 ms | 1,065.1 ms | 3.1% |
  | Zork III, wooden item in museum | 17,550 | 1,101.8 ms | 1,135.2 ms | 3.0% |
  | Zork III, hallway wall | 5,950 | 365.0 ms | 376.3 ms | 3.1% |

  Both layouts ran the same instructions. Overall, the ROM layout is 3.1% slower.
  The names are the script's old labels. Focus had moved by one row since they were
  written, so some name a different object from the one measured.
- **Per instruction:** the ROM layout adds about 32 cycles per instruction, on top of
  about 1,050. That is more than the audit's worst-case estimate of 3 cycles.
  - The audit counted only story byte reads.
  - The rest is probably mGBA's cartridge timing. A slow ROM read interrupts the
    cartridge prefetch, which also slows the interpreter's own code fetches from ROM.
  - Even so, the cost is about a thirtieth of a second on the slowest menu.
- **The other six records** in `profile-primary-actions.lua` opened Room actions instead
  of an object, in both layouts, and were not timed. The script is now corrected.

## Interpreter in IWRAM

The freed EWRAM made room to run the interpreter from IWRAM, the GBA's fast memory.

- **Moved out of IWRAM:** the suspended action probe, 19.4 KB. It is only copied in bulk.
- **Moved into IWRAM:** 14 KB of hot interpreter code and the 6.6 KB live interpreter
  state. `src/gba.ld` picks the functions by name, and `src/start.S` copies them at boot.
- **Memory left:** 66 KB of EWRAM, and 1.7 KB of IWRAM above the 4.5 KB stack reserve.

All 12 profile records ran in mGBA on both builds, from the same saves. Story time is the
time spent running story code. The table under "Menus prepared ahead" has the waits.

| Action menu | Instructions | Story time before | Story time after |
|---|---|---|---|
| Zork I, Living Room, wooden door | 0 | 0 ms | 0 ms |
| Zork I, Living Room, sword | 5,027 | 323 ms | 116 ms |
| Zork I, Cellar, chute | 16,849 | 1,075 ms | 384 ms |
| Zork I, Treasure Room, stiletto | 7,765 | 511 ms | 183 ms |
| Zork II, Gazebo, china teapot | 14,172 | 914 ms | 327 ms |
| Zork II, Riddle Room, stone door | 7,517 | 484 ms | 173 ms |
| Zork II, West Viewing Room, west wall | 4,260 | 271 ms | 97 ms |
| Zork III, Parapet, dungeon master | 5,697 | 365 ms | 131 ms |
| Zork III, Prison Cell, bronze door | 10,351 | 649 ms | 232 ms |
| Zork III, Museum, button | 12,547 | 800 ms | 286 ms |
| Zork III, Museum Entrance, stone door | 8,401 | 537 ms | 192 ms |
| Zork III, Hallway, wooden wall | 15,382 | 966 ms | 346 ms |

- **Story code runs 2.8 times as fast:** about 383 cycles per instruction, down from 1,071.
- **Same behavior:** both builds ran the same number of instructions in every menu. The
  final screens were identical apart from the timing overlay.
- **Not tested:** real GBA hardware. `make test` runs on the host, so it does not exercise
  the IWRAM code; only the mGBA run does.

## Menus prepared ahead

While the player reads a room, or a list of objects, the game now works out the action
menus they might open next. It starts with the highlighted object and remembers 16 menus
instead of 2, which costs 4.2 KB of EWRAM.

- **When it runs:** after 8 idle frames, for about 8 ms a frame. Any press stops it, unless
  that press opens the menu being prepared, which then carries on from there.
- **When it starts over:** every command retires all prepared menus, as before.
- **Left out:** climbable objects with no known route, such as the Cellar chute. Listing
  their actions starts with a check that blocks for up to 25 frames.
- **Short taps:** the audio interrupt now samples the buttons, so a tap that starts and
  ends during drawing or menu work still counts. Taps made during a turn are dropped.

Waits are in frames, at 60 a second, from the press until the final list is ready. These
are release ROMs in mGBA, with sound, from the same saves.

| Action menu | 9a35f5a | 3da5d1b | Opened at once | After reading for 2 s | Whole room ready |
|---|---|---|---|---|---|
| Zork I, Living Room, wooden door | 1 | 1 | 1 | 1 | 198 |
| Zork I, Living Room, sword | 36 | 21 | 21 | 6 | 197 |
| Zork I, Cellar, chute | 100 | 54 | 54 | 55 | 278 |
| Zork I, Treasure Room, stiletto | 66 | 43 | 43 | 8 | 785 |
| Zork II, Gazebo, china teapot | 99 | 56 | 57 | 1 | 368 |
| Zork II, Riddle Room, stone door | 60 | 37 | 37 | 1 | 297 |
| Zork II, West Viewing Room, west wall | 36 | 23 | 23 | 1 | 369 |
| Zork III, Parapet, dungeon master | 54 | 36 | 36 | 1 | 626 |
| Zork III, Prison Cell, bronze door | 82 | 50 | 51 | 1 | 647 |
| Zork III, Museum, button | 90 | 52 | 52 | 1 | 454 |
| Zork III, Museum Entrance, stone door | 70 | 45 | 45 | 1 | 231 |
| Zork III, Hallway, wooden wall | 106 | 61 | 61 | 1 | 757 |

- **Same menus:** tests compare prepared menus with ones worked out on demand, and check
  that the story state is unchanged.
- **Input:** 240 of 240 one-frame and two-frame taps registered while menus were being
  prepared. The main loop pauses for up to 8 frames at worst, so a press can take about
  0.13 seconds to show.
- **Correction:** an earlier version of this document gave waits from PROFILE builds. Their
  story timer shared timer 2 with the menu time limit, so the limit never applied and those
  waits were wrong. Story times were not affected. The story timer now uses timer 3.

## Next steps

1. Check the new build on a real GBA.
2. Decide what the remaining EWRAM is for, for example undo.
