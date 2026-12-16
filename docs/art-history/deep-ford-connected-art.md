# Deep Ford and connected rooms

The revisions use the Deep Ford review gallery's selected views. The game keeps
collectible objects and changing figures in the foreground so their state can
follow the story. The two garden roofs were revised to show cavern rock with
sparse glowing moss, as described in the garden text. Hanging fronds were
removed from the ceiling while the planted garden remains below.

## Source views

Source filenames refer to the Deep-Ford-review gallery. Native backgrounds are
resized to the scene dimensions with Lanczos resampling. The ledge views use
the gallery's game-sized versions. The north garden is fitted to the visible
240 × 76 band to retain its roof and gazebo.

| Game asset | Gallery source |
| --- | --- |
| `z2_deep_ford` | `ford-arch-damage-full.png` |
| `z2_marble_hall` / `z2_marble_open` | `hall-closed-arch-damage-full.png` / `hall-open-arch-damage-full.png` |
| `z2_ravine_ledge` / `z2_end_ledge` | `ravine-ledge.png` / `end-ledge.png` |
| `z2_stream_path` / `z2_stream_path_open` | `path-closed-matched-door-full.png` / `path-open-shallow-seams-full.png` |
| `carousel` / `dragon_room` | `carousel-proposed-full.png` / `dragon-room-proposed-full.png` |
| `z2_tiny_room` / `z2_tiny_open` | `tiny-closed-keeper-full.png` / `tiny-open-soft-matched-full.png` |
| `z2_dreary_room` / `z2_dreary_open` | `dreary-closed-aligned-full.png` / `dreary-open-soft-matched-full.png` |
| `z2_stone_bridge` / `z2_dragons_lair` | `stone-bridge-proposed-full.png` / `dragons-lair-proposed-full.png` |
| `z2_formal_garden` / `z2_garden_north` | `formal-garden-rock-roof-full.png` / `garden-north-rock-roof-full.png` |

The garden edit instructions replaced hanging foliage with natural gray-brown
cavern rock and sparse, flat patches of glowing moss. They asked to preserve
the hedges, roses, paths, gazebo, framing, perspective and lower lighting in the
existing pixel-art style.

## State and placement review

- The Marble Hall shortcut and the path's matching door use the same story
  flag. The Tiny and Dreary views use the oak door's open state.
- Door, grille, keyhole and lid focus boxes follow the visible hardware in each
  view. The table, bridge, garden landmarks and stream have updated bounds.
- The unicorn's ribbon and key follow its neck. The dragon and princess use
  foreground poses anchored to the revised room surfaces.
- Host focus rendering and the controller routes were checked. The route traces
  and the shared-state tests cover both door views. A fresh mGBA visual pass
  remains useful for hardware-scale review.

## Deep Ford and North End placement follow-up

The dead dragon at Deep Ford now sits in the stream. The lower part of its
existing pose is covered with the room's water texture and small breaks of
surface ripple. The sprite and its focus target remain separate from the room.

At the North End of Garden the unicorn stands on a grass verge in front of the
right hedge. Its ribbon and key move with its neck. The grass was made with the
built-in image generation tool using `garden-north-rock-roof-full.png` as the
edit target. The selected output is [garden-north-grass-source.png](garden-north-grass-source.png).
Only the verge was composited into `assets/z2_garden_north.png` after resizing
to 240 × 76. The surrounding room retains the prior game pixels.

The final image generation prompt follows.

> Edit this exact panoramic garden background. Add a broad, flat patch of natural short grass in the foreground, directly in front of and to the left of the curved right hedge, replacing only the dirt in that area. The patch must extend visibly toward the camera, occupying roughly x=51–76% of the image and y=78–96% of the image, an irregular shallow trapezoid in perspective with a generous flat grassy interior large enough for a grazing unicorn to stand on later. The back edge meets the hedge curb; the front edge feathers naturally into the dirt. Dense fine short olive-green grass with natural varied blade texture, subdued warm cavern lighting and matching existing pixel-painted game style. Keep the main path open on the left. No unicorn or animals. Preserve all existing architecture, composition, roof, flowers, hedges, gazebo and colors exactly. No raised platform, curb, new hedge, bright flat green blob, text or other additions.

The rebuilt ROM was checked in mGBA for rooms 231 and 234, including the dragon,
unicorn and key focus targets. The host test suite and updated route traces pass.
