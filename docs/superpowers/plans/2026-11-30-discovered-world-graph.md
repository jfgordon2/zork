# Discovered World Graph Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Persist a compressed discovered room graph, show it in a pannable global map, and route the player back through safe edges.

**Architecture:** A new `WorldGraph` module records directed, flagged edges as the player moves. It replaces the trail in the save bank, serializes as a grouped/compressed stream, and feeds both the existing 3×3 local map and a new pannable world view. Layout is deterministic from discovered edges; no topology is invented.

**Tech Stack:** freestanding C11, ARM7TDMI, GBA SRAM (32 KiB), host C11 tests, Python profile tooling, mGBA for final visual checks.

**Spec:** `docs/superpowers/specs/2026-11-30-discovered-world-graph-design.md`

**Status:** implemented 2026-11-30. `make test`, `make test-roms`,
`make test-action-profiles`, `make test-button-screens`, and `make all` pass.

**Scope change (approved during implementation):** the local Compass and Vertical
3×3 views were removed. `Start → Map` opens the discovered world map directly, is
review-only, and shows vertical exits as same-size diagonal shadow copies for every
visible room: Down/In bottom-right filled, Up/Out top-left outline. `L` loads the
Up/Out room into the map, `R` the Down/In room; the D-pad pans the current plane.
Compass links remain between rooms.

## Global Constraints

- No `malloc`, no floating point, no libc calls in cartridge code.
- Pre-graph saves still load the story with an empty graph; no trail conversion.
- All graph data is per chapter; new game and in-story restart clear it.
- `make test`, `make all`, `make test-roms`, `make test-action-profiles`, and
  `make test-button-screens` must stay green.
- One task per commit; do not combine save-format and UI changes.
- Do not change artwork or transcript encoding.
- Room IDs are 1..255; directions 0..11 follow `path_commands`, 12 means portal.

## Review Focus

1. Way-back after Continue when a direction has several destinations.
2. Portal and dark-room moves; every room change gets an edge without inventing one.
3. One-way/conditional flag transitions, especially after a refused return.
4. Corrupt graph sections are rejected without losing the story snapshot.
5. World-view cursor/pan bounds and route warning rendering.

---

### Task 1: WorldGraph model and pathfinding

**Files:**
- Create: `src/world_graph.h`
- Create: `src/world_graph.c`
- Create: `tests/world_graph_test.c`
- Modify: `Makefile`

**Interfaces:**
```c
enum {
    GRAPH_EDGE_CAP = 512,
    GRAPH_DIR_OTHER = 12,
    GRAPH_UNRETURNED = 0x10,
    GRAPH_ONE_WAY = 0x20,
    GRAPH_CONDITIONAL = 0x40
};
typedef struct { uint8_t from, dir_flags, to; } GraphEdge;
typedef struct {
    GraphEdge edges[GRAPH_EDGE_CAP];
    uint16_t count;
    uint8_t last_from, last_dir, last_to;
} WorldGraph;

void world_graph_reset(WorldGraph *graph);
unsigned world_graph_opposite(unsigned direction);
void world_graph_record(WorldGraph *graph, unsigned from, unsigned direction, unsigned to);
void world_graph_blocked(WorldGraph *graph, unsigned from, unsigned direction);
uint8_t world_graph_destination(const WorldGraph *graph, unsigned from, unsigned direction);
unsigned world_graph_path(const WorldGraph *graph, unsigned from, unsigned to,
                          uint8_t *directions, unsigned capacity,
                          bool allow_one_way, bool *used_one_way);
```

- [ ] **Step 1: Write failing tests** in `tests/world_graph_test.c`:
  - `record(10,0,20)` adds one edge with `GRAPH_UNRETURNED`, `destination(10,0)==20`.
  - `record(20,2,10)` clears `UNRETURNED` on both edges.
  - Repeating `record(10,0,20)` does not increase `count`.
  - `record(10,0,21)` marks both `(10,0,20)` and `(10,0,21)` `CONDITIONAL`.
  - `blocked(10,0)` after `record(10,0,20)` adds a `to==0` conditional marker and marks
    `(10,0,20)` `CONDITIONAL`.
  - `record(20,2,10); blocked(10,0);` marks `(10,0,20)` `ONE_WAY`; a later
    `record(10,0,20)` after a successful `record(20,2,10)` clears `ONE_WAY`.
  - `destination` prefers `last_*` after a restore-like sequence.
  - Filling 512 edges and adding one more evicts the oldest edge not incident to the
    current room; the current room's edges survive.
  - Path `10→20→30` returns directions `{0,0}` with cost/preference; a conditional
    edge is chosen only over a longer safe path when no safe path exists; one-way edges
    are excluded unless `allow_one_way`, then `used_one_way` is true.
- [ ] **Step 2: Run and watch fail.** `make build/world-graph-test` must fail because
  the module is missing. Add the binary to `test` and run `build/world-graph-test`.
- [ ] **Step 3: Implement `world_graph.c`** with insertion-order LRU (move-to-end),
  flag transitions, `last_*`, and Dijkstra costs normal=1, unreturned=2,
  conditional=3, one-way=4 when allowed.
- [ ] **Step 4: Run the test and the full suite.** Expected: graph tests pass;
  `make test` passes.
- [ ] **Step 5: Commit.** `feat: add compressed world graph model`

### Task 2: Compression codec and legacy conversion

**Files:**
- Modify: `src/world_graph.h`, `src/world_graph.c`
- Modify: `tests/world_graph_test.c`

**Interfaces:**
```c
enum { GRAPH_ENCODED_MAX = 2 + 2 * GRAPH_EDGE_CAP + 2 * 256 };
unsigned world_graph_encode(const WorldGraph *graph, uint8_t *out, unsigned capacity);
bool world_graph_decode(WorldGraph *graph, const uint8_t *in, unsigned size);
```

- [ ] **Step 1: Write failing tests:** round-trip an empty graph and a mixed graph
  (portals, conditional, one-way, 200+ edges); assert byte-for-byte stability and
  `count`/flags preserved. Reject a truncated count, a room delta overflow, an edge
  count past the remaining bytes, `direction > 12`, and duplicate `(from,dir,to)`.
- [ ] **Step 2: Run tests; watch them fail.**
- [ ] **Step 3: Implement grouped encoding:** `u16 count`, then per room
  `u8 delta, u8 edge_count`, then `u8 dir_flags, u8 to` sorted by direction/to.
  `world_graph_encode` returns 0 if `capacity` is too small.
- [ ] **Step 4: Run tests and suite.** Expected: pass.
- [ ] **Step 5: Commit.** `feat: compress and decode the world graph`

### Task 3: Save-format integration

**Files:**
- Modify: `src/save.h`, `src/save.c`
- Modify: `tests/story_test.c`
- Modify: `Makefile` (remove `src/trail.c` from test sources after migration)

**Interfaces:**
- `save_write_with_transcript(..., const WorldGraph *graph, ...)`
- `save_read_with_transcript(..., WorldGraph *graph, ...)`
- `save_write` / `save_read` likewise.
- New constants: `GRAPH_MAGIC = 0x4757`, `GRAPH_HEADER_SIZE = 11`.

- [ ] **Step 1: Write failing tests** in `tests/story_test.c`:
  - Save a graph with a two-way edge, conditional edge, portal, and last move; read it
    back into a zeroed graph; assert all flags, `last_*`, and transcript.
  - Corrupt the graph magic/hash/length; assert `save_read_with_transcript` still
    returns true, loads the story snapshot, yields an empty graph, and skips the
    transcript rather than crashing.
  - Assert an old `TRAIL_MAGIC` checkpoint still loads the story with an empty graph.
- [ ] **Step 2: Run and watch fail.**
- [ ] **Step 3: Implement the graph section** after `end`: 11-byte header
  (`magic,length,hash^sequence,last_from,last_dir,last_to`), grouped data, then the
  existing transcript header/data. Read `GRAPH_MAGIC`; there is no legacy trail path.
  Pack graph before transcript; if the graph does not fit, trim LRU non-current edges
  and retry; empty graph is allowed. A malformed graph section yields an empty graph,
  no transcript, and a valid story snapshot.
- [ ] **Step 4: Run tests and suite.**
- [ ] **Step 5: Commit.** `feat: persist the world graph in saves`

### Task 4: Capture every room transition

**Files:**
- Modify: `src/trilogy.c`
- Modify: `tests/button_replay_test.c`

- [ ] **Step 1: Write failing tests** in `check_world_graph_capture`:
  - `south` from West of House creates `(64,2,209)` with `UNRETURNED`.
  - `north` back creates `(209,0,64)` and clears `UNRETURNED` on both.
  - `enter window` from Outside House creates an edge whose direction is the unique
    static `in` exit (10), or `GRAPH_DIR_OTHER` when no unique exit exists.
  - A blocked direction adds a conditional marker and marks the reverse edge one-way.
  - A dark-room move is recorded (navigate to the cellar or call the graph hook after
    forcing `dark` in the test).
- [ ] **Step 2: Run and watch fail.**
- [ ] **Step 3: Implement capture.** Add `turn_room` set in `send_command` before
  `z_submit`. Capture `travel_room` for exact path commands even when dark. In
  `complete_turn`, compare `z_global(0)` to `turn_room`; record successful moves,
  blocked exact-direction moves, and non-directional moves (infer a unique static exit
  or use `GRAPH_DIR_OTHER`). Remove the `!story_dark` guard from graph recording; keep
  the visited bitmap lit-only.
- [ ] **Step 4: Run tests and suite.**
- [ ] **Step 5: Commit.** `feat: record discovered room transitions`

### Task 5: Reset, save, and restore integration

**Files:**
- Modify: `src/trilogy.c`
- Modify: `tests/button_replay_test.c`

- [ ] **Step 1: Write failing tests:** after a route, save and restore; graph edges/flags
  and way-back survive. An in-story restart clears the graph. A new game clears it.
  `map_exit` for a direction with a known graph edge returns that edge's destination.
- [ ] **Step 2: Run and watch fail.**
- [ ] **Step 3: Replace `Trail trail` with `WorldGraph graph`,** update
  `write_progress`/`restore_progress`, call `world_graph_reset` from
  `reset_run_state`, and replace `trail_destination` in `map_exit` with
  `world_graph_destination`.
- [ ] **Step 4: Run tests and suite.**
- [ ] **Step 5: Commit.** `feat: persist and reset the discovered graph`

### Task 6: Local map edge styles

**Files:**
- Modify: `src/room_map.h`, `src/room_map.c`
- Modify: `src/trilogy.c`
- Modify: `tests/button_replay_test.c`

**Interfaces:**
```c
typedef struct { uint8_t room, style; } MapCell;
enum { MAP_STYLE_NONE, MAP_STYLE_TWO_WAY, MAP_STYLE_UNRETURNED,
       MAP_STYLE_CONDITIONAL, MAP_STYLE_ONE_WAY, MAP_STYLE_STATIC };
void draw_room_map(const MapCell cells[MAP_CELLS], bool vertical, unsigned cursor, unsigned current);
```

- [ ] **Step 1: Write failing tests:** a synthetic 3×3 map renders solid, dashed,
  dotted, arrow, and dim-static connectors without OOB pixels; the static fallback is
  only used when no graph edge exists.
- [ ] **Step 2: Run and watch fail.**
- [ ] **Step 3: Implement `MapCell` mapping in `map_exit`** and dashed/dotted/arrow
  drawing. Keep static fallback dim and labeled in the legend.
- [ ] **Step 4: Run tests and suite.**
- [ ] **Step 5: Commit.** `feat: style local map edges by discovery state`

### Task 7: World layout

**Files:**
- Create: `src/world_map.h`, `src/world_map.c`
- Modify: `src/trilogy.c`
- Create: `tests/world_map_test.c` (or add to `world_graph_test.c`)

**Interfaces:**
```c
typedef struct {
    uint8_t room;
    int16_t x, y;
    uint8_t flags;
    bool frontier;
} WorldNode;

unsigned world_map_layout(const WorldGraph *graph, unsigned root,
                          WorldNode nodes[256], unsigned capacity);
void world_map_add_frontier(WorldNode nodes[256], unsigned *count,
                            const uint8_t visited[VISITED_BYTES], unsigned root);
```
- [ ] **Step 1: Write failing tests:** two disconnected components both appear; a
  portal edge offsets its target by two cells; colliding targets use deterministic
  spiral nudges; frontier stubs appear for static exits to unvisited rooms and disappear
  when visited; layout is stable across repeated calls.
- [ ] **Step 2: Run and watch fail.**
- [ ] **Step 3: Implement BFS layout** using direction vectors, components packed on a
  shelf, portal edges offset, and the frontier helper.
- [ ] **Step 4: Run tests and suite.**
- [ ] **Step 5: Commit.** `feat: lay out the discovered world graph`

### Task 8: World view and input

**Files:**
- Modify: `src/world_map.h`, `src/world_map.c`
- Modify: `src/trilogy.c`
- Modify: `tests/button_replay_test.c`

- [ ] **Step 1: Write failing tests:** `L/R` cycles local compass → local vertical →
  world; D-pad pans and stays within node bounds; cursor moves one cell; `A` selects a
  visited room and recenters; `SEL` opens Places; `B` returns to pause; rendering stays
  inside 240×160.
- [ ] **Step 2: Run and watch fail.**
- [ ] **Step 3: Implement** view cycling, world viewport state, cell cursor, labels
  (3–4 character abbreviations; full name in the footer), current-room gold, frontier
  `?`, and edge styles.
- [ ] **Step 4: Run tests and suite.**
- [ ] **Step 5: Commit.** `feat: add the pannable world map view`

### Task 9: Route back and irreversible warning

**Files:**
- Modify: `src/trilogy.c`
- Modify: `src/world_map.c`
- Modify: `tests/button_replay_test.c`

- [ ] **Step 1: Write failing tests:** from a known graph, route to a destination
  returns safe directions; a graph with only a one-way connection produces no safe
  route but an `allow_one_way` path with `used_one_way`; the world view draws the warning
  path red/dashed with arrowheads and the footer prefixes the first direction with `!`.
- [ ] **Step 2: Run and watch fail.**
- [ ] **Step 3: Implement** route selection, path highlight, warning style, and footer
  text; selecting a place from Places centers and routes to it.
- [ ] **Step 4: Run tests and suite.**
- [ ] **Step 5: Commit.** `feat: route back through the discovered graph`

### Task 10: Capacity, documentation, and mGBA

**Files:**
- Modify: `tests/button_replay_test.c`, `tests/story_test.c`
- Modify: `docs/player-guide.md`, `README.md`
- Modify: `Makefile` if new tests need targets.

- [ ] **Step 1: Add pressure tests:** graph at 512 edges + transcript + story snapshot
  saves and restores; overflow trims oldest non-current edges; an empty graph still
  saves. Add a button replay that walks, saves, restores, and routes back.
- [ ] **Step 2: Run `make test`, `make test-roms`, `make test-action-profiles`,
  `make test-button-screens`, and `make all`.**
- [ ] **Step 3: Run mGBA** with a Royal Puzzle checkpoint: open the world view, verify
  current room, a frontier stub, a solid edge, a conditional/one-way style, and a route
  back. Capture screenshots.
- [ ] **Step 4: Update player guide and README** with the new map controls and legend.
- [ ] **Step 5: Commit.** `docs: document the discovered world map`

---

## Self-review notes

- Every design section maps to a task: model/compression (1–2), save (3), discovery
  (4), lifecycle (5), local map (6), layout/view (7–8), routing (9), verification (10).
- `Trail` removal happens in Task 3/5; legacy parsing is covered by the checkpoint test.
- The one-way warning path is both a pathfinding test and a rendering test.
- Open builder decisions left in the spec (label width, vertical badges, Dijkstra
  details) do not block the tasks above.
