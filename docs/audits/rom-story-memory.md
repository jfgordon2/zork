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

## Next steps

1. Build layout B on a branch behind a compile-time switch, so both layouts can be built
   from one tree.
2. Run `make test` and `make memory-audit` against it. Every route, save, and restore
   test must pass unchanged.
3. Measure on the GBA: `make PROFILE=1 zork-trilogy.gba` in mGBA, comparing turn times
   and menu-probe times between the two builds on the same saves. Busy rooms and the
   action menu are the cases to watch.
4. If the cost is acceptable, make B the default and decide what the freed 72 KB is for,
   for example undo or a longer Story so far.
