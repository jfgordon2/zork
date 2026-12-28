# Cartridge architecture

`src/trilogy.c` owns the frame loop and coordinates input, the interpreter,
turn completion, and drawing. The frame loop also budgets action-menu probes
and prefill. `src/zmachine.c` adapts the vendored interpreter to the cartridge
and implements the version-specific difficulty hooks at the opcode boundary.

## Where changes belong

- Put story object and global numbers in `src/story/zorkN/ids.h`. Include the
  chapter's header directly where those numbers are read. `src/chapter.c`
  registers each bundled story and the numbers used by shared item queries.
- Put puzzle, room, and story exceptions in the chapter's `actions.c`,
  `travel.c`, `turns.c`, or art files. Use the other chapters' corresponding
  files to see which behavior they share. The small `story_core` registry
  lets the interpreter and object tests link chapter scenes, targets, and
  actions without the full app. The remaining hooks are in `chapter_rules`.
- Keep common action construction and menu filtering in `interaction.c` and
  `menu_filter.c`. The action-profile data in `data/` speeds up common cases.
  The interpreter remains the source of truth for command effects.
- Keep route search and live destination checks in `route_guidance.c` and
  `travel_rules.c`. `world_graph.c` stores the observed connections and
  supplies the search algorithm. The room, Paths, and map screens display the
  route using their own layouts.
- Keep screen layout and controls in `src/ui/`, reusable drawing in the
  shared renderer, and room-specific artwork and targets in the chapter's art
  files. Keep SRAM encoding in `save.c`. A story turn's outcomes are classified
  before sound selection so the map and achievements can use the same events.

## Verification

Use `make test` for the host tests and golden controller playthroughs,
`make test-action-profiles` for the generated action data,
`make test-typed-only` for answers no menu reaches, and
`make test-button-screens` for gallery states. Use `make test-roms` for the
cartridge build and `make rom-budget` to check RAM headroom. Timing changes
need emulator or hardware measurements in addition to the host replays.
