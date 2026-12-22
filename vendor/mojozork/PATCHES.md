# Changes from upstream MojoZork

`mojozork.c` is Ryan C. Gordon's MojoZork (zlib license, see `LICENSE.txt`),
changed to run freestanding on the Game Boy Advance. `src/zmachine.c` includes
it and supplies the `port_*` functions it calls.

The closest upstream revision is
[icculus/mojozork@465168b](https://github.com/icculus/mojozork/commit/465168b)
("mojozork.c: Reformatted to a more modern Ryan coding style.", 2025-10-14), the
last upstream change to `mojozork.c` as of 2026-12-11. To see every change:

```
git clone https://github.com/icculus/mojozork /tmp/mojozork
git -C /tmp/mojozork show 465168b:mojozork.c | diff -u - vendor/mojozork/mojozork.c
```

## What changed, and why

**No C library.** The standard headers, `malloc`, `free`, `snprintf`, `strdup`
and `time` are gone. Debug output compiles to nothing. Text is decoded into one
static 2,048-byte buffer; the longest string in the three stories is Zork III's
mirror-box description at 1,334 characters, and a longer one stops with an error.

**Two copies of the story.** The writable dynamic memory lives in RAM
(`story`, the first `ram_len` bytes), and everything else is read from the
unchanging image on the cartridge (`rom`). `story_read_ptr()` and
`story_offset()` pick the right one. Routines, packed addresses and the program
counter always point into `rom`.

**Writes stay inside dynamic memory.** `storew`, `storeb` and `put_prop`
silently ignore a write at or past `staticmem_addr`, so a story bug can't
overwrite code or text.

**Aligned memory access.** `loadw` and the copying of routine locals move bytes
one at a time instead of through a `uint16` pointer, because the ARM7TDMI
can't read unaligned halfwords.

**Arithmetic and randomness through the port.** Signed division and remainder
call `port_signed_divide()`, since the GBA has no divide instruction. `random`
uses a small linear congruential generator seeded by `port_entropy()`, with
`port_unsigned_remainder()` for the range.

**Input is a suspension, not a blocking read.** `read` sets
`waiting_for_line` and returns, and the game loop resumes the machine once the
player picks a command. The tokenizer is rewritten to use the story's sorted
dictionary with a binary search, plus a 16-entry cache of recent words.

**Questions about no object.** The stories sometimes ask about object 0, such as
Zork I's "fight" on the river. `test_attr`, `get_prop`, `get_prop_addr`,
`get_parent`, `get_sibling` and `get_child` answer as if it had no attributes,
properties or relations, where upstream stops with an error. Changing object 0
is still an error, except in `clear_attr`.

**Screen, save and restore belong to the port.** The status bar code is
removed (the GBA interface reads the status variables itself, and the header
flag for it is cleared). `save`, `restore`, `restart`, output streams 1 and 3,
`print_num`, and printing a missing object call `port_*` hooks. When the menus
probe a command in the background, `port_probe_discards_screen_text()` makes the
print opcodes skip their output.

**Text.** ZSCII 155 to 223 are transliterated to the nearest ASCII letter
(the font is ASCII only), tab and sentence space print as a space, and decoding
stops with an error rather than read past the end of the story. One state in
the original Zork II refers to a description past the end of the file; it
prints "something" instead.

**Hooks for tests.** `Z_AUDIT_TABLE` and `Z_AUDIT_TEXT_WORD` default to nothing
and let an audit build count memory reads. Under `VISUAL_QA`,
`z_debug_decode_zscii_char()` exposes the character mapping to the tests.

**Removed.** The stdio front end (`main`, `loadStory`, `die`, the stdio writer),
the startup script, and the status bar fields.

The difficulty patches, IWRAM placement and the rest of the integration live in
`src/zmachine.c` and `src/gba.ld`, not in this file.
