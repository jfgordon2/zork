# Discovered world graph

Date: 2026-11-30
Status: approved

## Intent

The current map is a 3×3 local view built from the visited bitmap, the recent trail, and
static room exits. It answers “what is next to me?” but not “how do I get back to the
Trophy Room?” or “which places did I miss?”.

Add a **persisted, discovered world graph**: every room-to-room move the player actually
makes is recorded as a directed edge. The existing local view stays, and a new pannable
world view shows the discovered graph with one-way, unreturned, and conditional edges
marked. A selected destination can be routed back to.

## Goals

- Record only edges the player has traversed; never invent a connection from static data.
- Persist the graph per chapter through save/restore, Continue, and in-story restart.
- Keep the local 3×3 view for quick navigation.
- Add a pannable global view with room labels, current-room highlight, and a path to a
  chosen destination.
- Show rooms that have been seen but not entered as frontier `?` stubs.
- Distinguish two-way, unreturned, one-way, and conditional edges visually.
- Fit comfortably in the existing save bank; the transcript keeps whatever space remains.

## Non-goals

- Migrating pre-graph saves. They still load the story, but the graph starts empty.
- A fully automatic map of the story’s static exits.
- Revealing names of unvisited rooms.
- A force-directed or non-deterministic layout.
- Changing the story parser, action menus, or transcript format.
- Reconstructing edges from transcript text.

## Constraints

- GBA screen 240×160; D-pad, A/B, L/R, Select, Start only.
- SRAM is 32 KiB in six 5,120-byte banks. One bank already holds the story snapshot,
  visited bitmap, visual state, trail, and transcript.
- Room IDs are 1..255; `VISITED_BYTES = 32` already covers them.
- The story snapshot (`end`) is ~825 bytes in the Royal Puzzle checkpoint; ~4.2 KB is
  free for graph + transcript.
- The implementation must keep old saves readable.

## Approaches considered

1. **Deduped edge log.** Simple, exact, ~3 bytes per edge, but larger than needed.
2. **Bitmask + ROM static topology.** Smallest, but static exits can be wrong for
   conditional/dynamic rooms and a direction can lead to different rooms by state.
3. **Compressed edge log.** Chosen: group edges by source room and pack direction+flags
   into one byte. Exact semantics, ~2 bytes per edge, simple to decode.

## Design

### 1. Graph model

```c
enum {
    GRAPH_EDGE_CAP = 512,
    GRAPH_DIR_UNRETURNED = 0x10, // reverse move not observed
    GRAPH_DIR_ONE_WAY    = 0x20, // reverse move was refused
    GRAPH_DIR_CONDITIONAL= 0x40, // same source+direction varied or was blocked
};

typedef struct {
    uint8_t from;
    uint8_t dir_flags; // low nibble: 0..11 path direction
    uint8_t to;        // 0 means a blocked/conditional marker with no destination
} GraphEdge;

typedef struct {
    GraphEdge edges[GRAPH_EDGE_CAP];
    uint16_t count;
} WorldGraph;
```

Edges are kept in least-recently-used order: a traversed edge moves to the end. When
full, drop the oldest edge not incident to the current room; if every edge is incident,
drop the oldest. This preserves the immediate way back.

### 2. Discovery rules

`complete_turn()` already knows `travel_room` and `travel_direction`:

- Successful move `A --dir--> B`:
  - Find `(A, dir, B)`, add it, and mark it `UNRETURNED`.
  - If `(B, opposite(dir), A)` exists, clear `UNRETURNED` on both.
  - If another `(A, dir, B')` exists, mark both `CONDITIONAL`.
  - If `(B, opposite(dir), A)` is a blocked marker, mark the forward edge `ONE_WAY`.
- Blocked move (the room did not change):
  - Add or update `(A, dir, 0)` with `CONDITIONAL`.
  - If a destination edge exists for `(A, dir)`, mark it `CONDITIONAL` too.
- Graph updates happen only when not dark, matching the visited bitmap.
- New game and in-story restart clear the graph with the rest of the run state.

### 3. Route back

- `graph_destination(from, dir)` returns the most recent destination edge.
- `graph_path(from, to, out, capacity)` runs BFS/Dijkstra over destination edges.
  Normal edges cost 1, unreturned 2, conditional 3, so a safe route is preferred over a
  shorter conditional one.
- The first direction and hop count are shown in the footer. The full path is drawn in
  gold in the world view.
- The local view continues to use `graph_destination` for “Way back”.

### 4. Save format

Replace the trail section with a graph section. Layout after the story snapshot:

```
GRAPH_HEADER (11 bytes): magic 2, length 2, hash 4, last_from 1, last_dir 1, last_to 1
GRAPH_DATA:
  u16 edge_count
  for each room with edges, sorted by room:
    u8 room_delta_from_previous (first room absolute)
    u8 edge_count_for_room
    for each edge, sorted by direction then destination:
      u8 dir_flags
      u8 to
TRANSCRIPT_HEADER + TRANSCRIPT_DATA (existing format)
```

- Worst case 512 edges: 2 + 2 bytes/edge + 2 bytes/room = ~1.5 KiB.
- The graph hash is XORed with the bank sequence like the trail hash.
- New saves write `GRAPH_MAGIC`; pre-graph saves load the story with an empty graph
  (their trail/transcript tail is ignored). A malformed graph section is treated as an
  empty graph and the transcript is skipped; the story snapshot still loads.
- Story snapshot validation (`save_exists`) is unchanged; a save without a graph section
  is still valid.
- `save_write_*`/`save_read_*` take `const WorldGraph *` instead of `const Trail *`.
  `Trail` and its 320-link storage are removed; `graph_destination` replaces
  `trail_destination`.

### 5. Local and global views

`Start → Map` keeps the local view. `L/R` cycles:

1. Local compass (existing 3×3).
2. Local vertical (`Up / Down / In / Out`).
3. World (new).

**World view**

- Deterministic grid layout: BFS from the current room over planar edges
  (`N/E/S/W/NE/SE/SW/NW`), target = source + direction vector. Collisions use a
  deterministic spiral nudge. Layout is recomputed on entry; no save cost.
- Viewport: 240×160 shows a small window of the grid; D-pad pans by one cell, with
  key-repeat. The current room is gold; visited rooms are paper; frontier stubs are dim
  `?` boxes.
- Room labels are 3–4 character abbreviations; the full name appears in the bottom bar
  for the selected cell.
- Edges: solid = two-way, dashed = unreturned, dotted/red = conditional, arrow = one-way.
- `A` on a visited room selects it and computes the route; `A` again recenters.
- `SEL` opens the existing Places list; choosing a place centers it and highlights the
  route.
- `B` returns to the pause menu.
- Header shows `Explored: N / M rooms` (M from the story’s room objects, not saved).

**Frontier / missed rooms**

For each visited room and each static direct exit to an unvisited room, add a `?` stub at
the neighbor coordinate. Stubs are not saved, never reveal names, and disappear when the
room is entered. Dynamic/conditional exits appear when traversed, not before.

### 6. Edge marking legend

| Style | Meaning |
| --- | --- |
| Solid | Moved both ways |
| Dashed | Only this direction observed; return untried |
| Arrow + “1-way” | Reverse move was refused |
| Dotted/red | Conditional; same direction varied or was blocked |
| Red dashed + arrows | Irreversible route shown because no safe route exists |

The local view uses the same styles on its straight connectors and badges.

## Testing

- Unit: dedup, reverse-edge 2-way upgrade, one-way/conditional flags, LRU eviction,
  graph pathfinding, frontier stubs, compressed round-trip, legacy trail conversion.
- Save: graph survives write/read; graph + transcript fit at the 512-edge cap; damaged
  graph sections are rejected without crashing.
- UI: local/global render within 240×160; pan bounds; path highlight; one-way warning
  route with arrowheads; no OOB writes.
- Button replay: walk a route, assert edges and flags; save/restore; restart clears.
- mGBA: Royal Puzzle and a conditional exit visually checked.

## Builder-check resolutions

1. **Recency across load.** The graph header stores the last successful move
   (`from, dir, to`, 3 bytes) so the way-back arrow survives Continue. Per-edge LRU age
   is in-memory only; after load, eviction order is the serialized order. Blocked
   markers do not take part in recency.
2. **Non-directional moves.** If the room changed but no compass direction was used,
   record a `DIR_OTHER` (12) edge. If the source room has exactly one static exit to the
   destination, use that direction instead. World view draws `DIR_OTHER` as a portal
   link with a distinct style.
3. **Darkness.** Capture the source room and direction before the move even when the
   source is dark, so dark-room exits are recorded. Dark destinations appear as dim
   graph nodes; the visited bitmap stays lit-only for Places. “Explored N/M” counts
   graph nodes, not the visited bitmap.
4. **Separate components.** Lay out every graph component; pack components on a
   deterministic shelf. Selecting a place from Places centers its component. Portal
   edges connect components and are drawn as portal links.
5. **Flag transitions.** On `A --dir--> B`: mark `UNRETURNED`; clear it on both sides
   when the reverse edge exists; set `ONE_WAY` when the reverse is a blocked marker;
   mark all `(A,dir)` destination edges `CONDITIONAL` when more than one destination is
   known. A blocked move from B marks the existing `A --dir--> B` edge `ONE_WAY`
   immediately. If the reverse later succeeds, clear `ONE_WAY` and remove the blocked
   marker. Visual precedence: `ONE_WAY` > `CONDITIONAL` > `UNRETURNED` > normal.
6. **One-way routing.** Normal routing excludes one-way edges. If no safe route
   exists, compute the shortest irreversible route and draw it in a warning style:
   dashed red line with an arrowhead on every one-way edge, footer text
   “One-way route” and the first direction prefixed with `!`. The player can still see
   how to get there, but the map never presents it as a safe return.
7. **World-view selection.** D-pad moves a cell cursor; the viewport follows when the
   cursor reaches an edge. `A` selects a visited room and computes the route; a second
   `A` recenters the viewport on it. `SEL` opens Places; `B` backs out.
8. **Local static fallback.** Keep it: a visited neighbor reachable by a static exit but
   never traversed is drawn as a dim “known exit” line, visually distinct from the four
   discovered styles.
9. **Save overflow.** Write the story snapshot, then the graph (bounded by the 512-edge
   cap and available space), then the transcript with the remainder. If the graph does
   not fit, drop LRU edges that are not incident to the current room. If even a minimal
   graph does not fit, write an empty graph; the save still succeeds.

## Open decisions left to the builder

- Exact 3–4 character label abbreviations and cell size.
- Whether the world view shows vertical edges as badges on the planar cell or in a
  separate vertical layer.
- BFS vs. small Dijkstra implementation details for weighted route preference.
- Whether frontier stubs use static direct exits only or also visible routine exits when
  the destination can be inferred safely.
