#include "rules.h"
#include "../../chapter.h"
#include "../../room_art.h"
#include "../../scene_art.h"
#include "../../scenes.h"
#include "../../ui/theme.h"
#include "../../visual_state.h"

// Zork III's additions to a room scene: the beam, the parapet's sundial, the
// mirror box, the guardians, the museum's exhibits and doors, and the jewel display.

static void draw_zork3_item_contents(unsigned object, ItemBounds bounds,
                                    const Targets *targets, unsigned focused) {
    // The seat, dial and button are drawn as part of the time machine sprite,
    // so frame them wherever the machine itself was placed.
    if (object == ZORK3_GOLD_MACHINE && in_scene(targets, focused)) {
        if (focused == ZORK3_MACHINE_SEAT || focused == ZORK3_SEAT_121)
            focus_feature_box(focused, bounds.x + 26, bounds.y, 26, 14, 3);
        else if (focused == ZORK3_DIAL)
            focus_feature_box(focused, bounds.x + 9, bounds.y + 4, 8, 8, 3);
        else if (focused == ZORK3_BUTTON)
            focus_feature_box(focused, bounds.x + 4, bounds.y + 4, 7, 7, 3);
        return;
    }
    if (object != ZORK3_PEDESTAL) return;
    int center = bounds.x + bounds.width / 2;
    int baseline = bounds.y + bounds.height;
    fill(center - 9, baseline - 4, 18, 4, RGB(76, 75, 69));
    fill(center - 7, baseline - 13, 14, 9, RGB(126, 126, 118));
    fill(center - 10, baseline - 15, 20, 2, RGB(182, 171, 142));
    fill(center - 8, baseline - 14, 16, 1, RGB(211, 195, 159));
}

static void draw_z3_jewel_display(unsigned room, const Color *background,
                                  const Targets *targets, unsigned focused) {
    if ((room != ZORK3_JEWEL_947 && room != ZORK3_JEWEL_PRESENT && room != ZORK3_JEWEL_PAST) ||
        !in_scene(targets, ZORK3_PEDESTAL)) return;

    static const unsigned jewels[] = {111, 174, 180};
    static const int8_t shifts[] = {-10, 0, 10};
    bool behind_cage = background == art_jewel_room;
    int center = behind_cage ? 106 : 120;
    int baseline = behind_cage ? 71 : 66;
    bool focused_drawn = false;
    for (unsigned i = 0; i < sizeof(jewels) / sizeof(jewels[0]); i++) {
        unsigned object = jewels[i];
        if (!in_scene(targets, object) || z_parent(object) != ZORK3_PEDESTAL) continue;
        const SceneSprite *art = item_pose(2, object);
        if (!art) continue;
        draw_contents_sprite(object, art, (ScenePoint){center + shifts[i], baseline}, 13, 9, false);
        if (object == focused) focused_drawn = true;
    }

    // Restore the foreground cage bars over the jewels. The bars are part
    // of the background art; copying their original pixels keeps the props behind
    // the cage instead of making them appear to float in front of it.
    if (behind_cage) {
        static const uint8_t bars[] = {98, 99, 100, 111, 112, 113, 122, 123, 124};
        for (int row = baseline - 10; row <= baseline; row++) {
            unsigned source_row = (unsigned)(row - 5);
            for (unsigned i = 0; i < sizeof(bars); i++) {
                unsigned x = bars[i];
                Color sample = background[source_row * SCREEN_W + x];
                pixel(x, row, sample);
            }
        }
    }

    // Selection corners sit above the cage bars so the focused jewel stays easy
    // to identify while preserving the physical depth of the scene.
    if (focused_drawn) {
        unsigned index = 0;
        while (index < sizeof(jewels) / sizeof(jewels[0]) && jewels[index] != focused) index++;
        if (index < sizeof(jewels) / sizeof(jewels[0])) {
            const SceneSprite *art = item_pose(2, focused);
            if (art) draw_contents_marker(focused, art, (ScenePoint){center + shifts[index], baseline}, 13, 9);
        }
    }
}

static void draw_z3_beam(unsigned room, const Targets *targets) {
    if (room != ZORK3_BEAM_ROOM && room != ZORK3_BUTTON_ROOM) return;
    bool present = room == ZORK3_BUTTON_ROOM || in_scene(targets, ZORK3_RED_BEAM_OF_LIGHT);
    if (!present) return;
    bool interrupted = z_parent(ZORK3_SWORD) == ZORK3_BEAM_ROOM;
    int y = room == ZORK3_BEAM_ROOM ? 59 : 53;
    int left = room == ZORK3_BEAM_ROOM ? 103 : 109;
    int right = room == ZORK3_BEAM_ROOM ? 137 : 131;
    if (interrupted && room == ZORK3_BEAM_ROOM) {
        scene_segment((ScenePoint){left, y}, (ScenePoint){113, y}, RGB(255, 115, 83));
        scene_segment((ScenePoint){127, y}, (ScenePoint){right, y}, RGB(255, 115, 83));
        fill(left - 1, y - 1, 3, 3, RGB(239, 72, 62));
        fill(right - 1, y - 1, 3, 3, RGB(239, 72, 62));
    } else if (!interrupted) {
        scene_segment((ScenePoint){left, y}, (ScenePoint){right, y}, RGB(255, 88, 67));
        scene_segment((ScenePoint){left, y + 1}, (ScenePoint){right, y + 1}, RGB(217, 55, 48));
        fill(left - 1, y - 1, 3, 4, RGB(242, 89, 66));
        fill(right - 1, y - 1, 3, 4, RGB(242, 89, 66));
    }
}

static void draw_sundial_digit(unsigned digit, int x, int y) {
    static const uint8_t rows[8][5] = {
        {2, 6, 2, 2, 7}, {6, 1, 2, 4, 7}, {6, 1, 2, 1, 6}, {5, 5, 7, 1, 1},
        {7, 4, 6, 1, 6}, {3, 4, 6, 5, 2}, {7, 1, 2, 2, 2}, {2, 5, 2, 5, 2}
    };
    if (digit < 1 || digit > 8) return;
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            if (!(rows[digit - 1][row] & (1u << (2 - col)))) continue;
            // The dark lower edge and warm upper glint make each mark read as cut into stone.
            pixel(x + col + 1, y + row + 1, RGB(75, 48, 27));
            pixel(x + col, y + row, row == 0 ? RGB(179, 129, 69) : RGB(93, 58, 31));
        }
    }
}

static void draw_z3_parapet(void) {
    static const uint8_t half_width[] = {
        54, 53, 53, 52, 51, 50, 49, 47, 46, 44, 42,
        40, 37, 34, 30, 26, 22, 17, 12, 6, 0
    };
    // Repaint the whole dial face as one pixel-art object so its numerals and grooves
    // share the same elliptical perspective, lighting, and stone palette.
    int cx = 120, cy = 68;
    for (int row = -20; row <= 20; row++) {
        unsigned depth = (unsigned)(row < 0 ? -row : row);
        int width = half_width[depth];
        int y = cy + row;
        Color face = row < -10 ? RGB(184, 128, 73) :
                     row < 0 ? RGB(177, 116, 61) :
                     row < 10 ? RGB(162, 99, 48) : RGB(145, 83, 40);
        fill(cx - width, y, width * 2 + 1, 1, RGB(75, 47, 27));
        if (width > 2) fill(cx - width + 2, y, (width - 2) * 2 + 1, 1, face);
        if (width > 7 && row < -13) fill(cx - width + 4, y, (width - 4) * 2 + 1, 1,
                                        RGB(199, 147, 88));
    }

    // Eight recessed dividers sit between the eight numbered sectors.
    static const int8_t edge_x[] = {20, 45, 45, 20, -20, -45, -45, -20};
    static const int8_t edge_y[] = {-16, -7, 7, 16, 16, 7, -7, -16};
    for (unsigned i = 0; i < 8; i++) {
        ScenePoint edge = {cx + edge_x[i], cy + edge_y[i]};
        scene_segment((ScenePoint){cx, cy + 1}, (ScenePoint){edge.x, edge.y + 1}, RGB(92, 57, 31));
        scene_segment((ScenePoint){cx - 1, cy}, (ScenePoint){edge.x - 1, edge.y}, RGB(194, 137, 76));
    }

    // Numerals sit at sector centers, not on top of the divider lines.
    static const int8_t dx[] = {0, 23, 32, 23, 0, -23, -32, -23};
    static const int8_t dy[] = {-13, -9, 0, 9, 13, 9, 0, -9};
    for (unsigned i = 0; i < 8; i++)
        draw_sundial_digit(i + 1, cx + dx[i] - 1, cy + dy[i] - 2);

    unsigned selected = visual_state_parapet_dial();
    if (selected < 1 || selected > 8) selected = 1;
    unsigned direction = selected - 1;
    ScenePoint start = {cx + dx[direction] / 8, cy + dy[direction] / 8};
    ScenePoint tip = {cx + dx[direction] * 3 / 4, cy + dy[direction] * 3 / 4};
    scene_segment((ScenePoint){start.x + 1, start.y + 1}, (ScenePoint){tip.x + 1, tip.y + 1},
                  RGB(77, 46, 24));
    scene_segment(start, tip, SCENE_GOLD);
    scene_segment((ScenePoint){tip.x, tip.y}, (ScenePoint){tip.x - dx[direction] / 8 - dy[direction] / 8,
                  tip.y - dy[direction] / 8 + dx[direction] / 8}, RGB(250, 210, 123));
    scene_segment((ScenePoint){tip.x, tip.y}, (ScenePoint){tip.x - dx[direction] / 8 + dy[direction] / 8,
                  tip.y - dy[direction] / 8 - dx[direction] / 8}, RGB(250, 210, 123));

    // Raised central button covers the pointer's pivot and catches the firelight.
    fill(cx - 5, cy - 2, 11, 5, RGB(80, 49, 27));
    fill(cx - 4, cy - 2, 9, 3, RGB(164, 102, 44));
    fill(cx - 3, cy - 3, 7, 1, RGB(218, 161, 82));
    fill(cx - 2, cy - 2, 5, 1, RGB(239, 184, 98));
    fill(cx - 3, cy + 1, 7, 1, RGB(125, 73, 33));
}

static void draw_z3_mirror_cues(void) {
    static const int8_t dx[] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int8_t dy[] = {-1, -1, 0, 1, 1, 1, 0, -1};
    unsigned direction = visual_state_mirror_arrow();
    int cx = 120, cy = 77;
    ScenePoint tip = {cx + dx[direction] * 8, cy + dy[direction] * 8};
    scene_segment((ScenePoint){cx, cy}, tip, SCENE_GOLD);
    scene_segment((ScenePoint){tip.x, tip.y}, (ScenePoint){tip.x - dx[direction] - dy[direction],
                  tip.y - dy[direction] + dx[direction]}, SCENE_GOLD);
    scene_segment((ScenePoint){tip.x, tip.y}, (ScenePoint){tip.x - dx[direction] + dy[direction],
                  tip.y - dy[direction] - dx[direction]}, SCENE_GOLD);

    // The short pole's hand grip rises above the rail when it is lifted.
    int pole_top = visual_state_mirror_pole_raised() ? 28 : 41;
    int pole_bottom = 55;
    fill(24, pole_top, 2, pole_bottom - pole_top, RGB(149, 98, 56));
    fill(23, pole_top, 4, 2, RGB(207, 161, 103));
    if (visual_state_mirror_pine_open()) {
        fill(178, 35, 18, 39, RGB(20, 25, 24));
        fill(176, 34, 2, 41, RGB(164, 116, 70));
        scene_segment((ScenePoint){179, 73}, (ScenePoint){194, 68}, RGB(101, 71, 48));
        scene_segment((ScenePoint){194, 68}, (ScenePoint){194, 38}, RGB(101, 71, 48));
    }
}

static void draw_z3_secret_door(void) {
    if (!z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN)) return;
    fill(103, 36, 34, 44, RGB(17, 23, 24));
    box(103, 36, 34, 44, RGB(17, 23, 24), RGB(119, 104, 83));
    for (int step = 0; step < 6; step++) {
        int y = 72 - step * 5, inset = step * 2;
        fill(106 + inset, y, 28 - inset * 2, 1, RGB(125 + step * 8, 110 + step * 7, 87 + step * 5));
    }
}

static void draw_z3_cliff_rope(unsigned room, const Targets *targets) {
    if (room == ZORK3_CLIFF_TOP && in_scene(targets, ZORK3_ROPE_47) && z_parent(ZORK3_ROPE_47) == room) {
        // Wrap the tree and lead the rope over the lip on the west side.
        scene_segment((ScenePoint){38, 50}, (ScenePoint){61, 57}, RGB(75, 49, 31));
        scene_segment((ScenePoint){38, 49}, (ScenePoint){61, 56}, RGB(224, 177, 116));
        scene_segment((ScenePoint){61, 56}, (ScenePoint){48, 67}, RGB(224, 177, 116));
        draw_hanging_rope(48, 67, 89);
        focus_feature_box(ZORK3_ROPE_47, 35, 46, 30, 44, 4);
    }
    if (room == ZORK3_CLIFF_LEDGE && in_scene(targets, ZORK3_ROPE_137)) {
        int end = story_cliff_rope_lowered() ? 76 : 49;
        scene_segment((ScenePoint){179, 36}, (ScenePoint){174, 40}, RGB(224, 177, 116));
        draw_hanging_rope(174, 40, end);
        focus_feature_box(ZORK3_ROPE_137, 170, 33, 13, end - 30, 3);
    }
}

static void draw_z3_guardians(unsigned room, unsigned focused) {
    int left_center, right_center, width, height, baseline;
    switch (room) {
        case ZORK3_GUARDIANS_HALL:
            // The player is passing between the pair, so they stand at full scale
            // on the near alcove floors.
            left_center = 44; right_center = 196; width = 38; height = 59; baseline = 82;
            break;
        case ZORK3_GUARDIANS_SOUTH:
            // From the mirror side, the same statues are farther up the corridor.
            left_center = 62; right_center = 178; width = 25; height = 39; baseline = 76;
            break;
        case ZORK3_GUARDIANS_NORTH:
            // From the north approach, they remain distant but slightly larger.
            left_center = 60; right_center = 180; width = 29; height = 44; baseline = 72;
            break;
        default:
            return;
    }
    int left_x = left_center - width / 2;
    int right_x = right_center - width / 2;
    int top = baseline - height;
    draw_scaled_scene_sprite(&ArtGuardiansLeft, left_x, top, width, height);
    draw_scaled_scene_sprite(&ArtGuardiansRight, right_x, top, width, height);
    if (focused == ZORK3_GUARDIANS) {
        // The target is the identical pair; frame both statues as one object.
        int x = left_x < right_x ? left_x : right_x;
        int right = (left_x > right_x ? left_x : right_x) + width;
        report_focused(ZORK3_GUARDIANS, x, top, right - x, height);
        corners(152, x - 2, top - 2, right - x + 4, height + 4, 4);
    }
}

static void draw_z3_unfinished_museum(unsigned room, const Targets *targets, unsigned focused) {
    if (room != ZORK3_TECHNOLOGY_PAST) return;
    static const struct {
        unsigned object;
        const SceneSprite *art;
        ScenePoint at;
        bool shadow;
    } exhibits[] = {
        {219, &ArtMuseumPlaqueMounted, {207, 44}, false},
        {92, &ArtMuseumGreyMachineExhibit, {47, 76}, true},
        {132, &ArtMuseumBlackMachineExhibit, {195, 72}, true},
    };
    for (unsigned i = 0; i < sizeof(exhibits) / sizeof(*exhibits); i++) {
        unsigned object = exhibits[i].object;
        if (z_parent(object) != room || !in_scene(targets, object)) continue;
        const SceneSprite *art = exhibits[i].art;
        draw_room_item(object, art, item_bounds(art, exhibits[i].at),
                       exhibits[i].shadow, focused == object);
    }
}

static void draw_z3_prison_master(unsigned room, const Targets *targets, unsigned focused) {
    if (room != ZORK3_PRISON_CELL || !z_attr(ZORK3_CELL_DOOR, ATTR_OPEN) || !in_scene(targets, ZORK3_DUNGEON_MASTER_11))
        return;
    // He stays in the corridor when the player enters the cell. Through the
    // open doorway he is visible at a distance; the closed door occludes him.
    ground_shadow(222, 58, 12);
    // The same sprite as his encounter figure.
    draw_scaled_scene_sprite(encounter_art(2, ZORK3_DUNGEON_MASTER_11), 222, 34, 12, 25);
    if (focused == ZORK3_DUNGEON_MASTER_11) report_focused(ZORK3_DUNGEON_MASTER_11, 222, 34, 12, 25);
}

static void draw_z3_manhole(unsigned focused) {
    // The story records the displaced cover in global 35 rather than OPEN.
    bool open = z_global(ZORK3_MANHOLE_OPEN) != 0;
    if (open) {
        fill(178, 58, 20, 6, RGB(29, 34, 33));
        fill(180, 59, 16, 4, RGB(19, 23, 23));
        scene_segment((ScenePoint){178, 58}, (ScenePoint){181, 55}, RGB(120, 124, 114));
        scene_segment((ScenePoint){195, 58}, (ScenePoint){192, 55}, RGB(100, 107, 101));
    }
    const SceneSprite *cover = &ArtKeyRoomManholeCover;
    ScenePoint at = open ? (ScenePoint){212, 73} : (ScenePoint){188, 65};
    draw_room_item(ZORK3_MANHOLE_COVER, cover, item_bounds(cover, at), false, focused == ZORK3_MANHOLE_COVER);
}

static void draw_jewel_room_door(unsigned room, unsigned focused) {
    if (room != ZORK3_JEWEL_947 && room != ZORK3_JEWEL_PRESENT && room != ZORK3_JEWEL_PAST)
        return;
    bool unfinished = room == ZORK3_JEWEL_PAST;
    bool open = z_attr(ZORK3_STONE_DOOR, ATTR_OPEN);
    // The west exit is seen on the right, matching the unfinished room.
    int x = unfinished ? 202 : 201, y = 31;
    int width = unfinished ? 25 : 26, height = unfinished ? 49 : 48;
    if (open) {
        Color edge = unfinished ? RGB(132, 87, 59) : RGB(79, 106, 92);
        if (unfinished)
            fill(x + 1, y + 1, width - 2, height - 2, RGB(47, 31, 34));
        // Preserve the arch in the finished Jewel Room. The slab is seen
        // edge-on against the right jamb, with the threshold below it.
        fill(x + width - 6, y + 3, 4, height - 4, edge);
        fill(x + width - 5, y + 3, 1, height - 4,
             unfinished ? RGB(158, 105, 66) : RGB(100, 122, 103));
        fill(x + 2, y + height - 2, width - 6, 1, edge);
    } else if (!unfinished) {
        box(x, y, width, height, RGB(53, 72, 67), RGB(100, 113, 96));
        fill(x + 2, y + 2, width - 4, 1, RGB(127, 135, 112));
        fill(x + 3, y + 4, 1, height - 8, RGB(72, 91, 80));
        fill(x + width - 4, y + 3, 2, height - 6, RGB(36, 55, 53));
        for (int row = 5; row < height - 3; row++) {
            int grain = (row * 7) % 9;
            fill(x + 5 + grain, y + row, 4, 1, RGB(57 + grain, 75 + grain, 69 + grain));
        }
    }
    if (focused == ZORK3_STONE_DOOR) focus_feature_box(ZORK3_STONE_DOOR, x - 1, y - 1, width + 2, height + 2, 3);
}

static void draw_museum_entrance_stone_door(void) {
    if (!z_attr(ZORK3_STONE_DOOR, ATTR_OPEN)) return;

    // Reuse the open doorway pixels while keeping the established room around them.
    for (int y = 23; y < 65; y++) {
        for (int x = 195; x < 222; x++) {
            pixel(x, y, art_z3_museum_cleft_open[(y - 5) * SCREEN_W + x]);
        }
    }
}

static void draw_puzzle_entrance_sandstone(void) {
    // Span the shaft opening while leaving its stone rim visible.
    static const uint8_t half_widths[] = {10, 23, 31, 37, 41, 44, 46, 48, 49, 50, 50};
    for (int y = 51; y < 91; y++) {
        int depth = y - 51;
        int section = depth / 4;
        int half = half_widths[section] +
                   (half_widths[section + 1] - half_widths[section]) * (depth % 4) / 4;
        for (int x = 110 - half; x <= 110 + half; x++) {
            int grain = (x * 17 + y * 23 + (x * y) % 13) % 9;
            int shade = 9 - depth / 5 + grain;
            if (x <= 112 - half || x >= 108 + half || depth < 2) shade -= 13;
            pixel(x, y, RGB(150 + shade, 108 + shade, 71 + shade));
        }
    }
}

static bool zork3_scenery(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    if (room == ZORK3_MUSEUM_ENTRANCE_PRESENT && !room_art_measuring()) draw_museum_entrance_stone_door();
    if (room == ZORK3_PRISON_CELL && !room_art_measuring()) {
        // Use the same bronze panel as the other cell, with either wooden door state.
        for (int y = 15; y < 53; y++)
            for (int x = 108; x < 150; x++)
                pixel(x, y, art_z3_prison_cell_bronze[(y - 5) * SCREEN_W + x]);
    }
    if (room == ZORK3_DAMP_PASSAGE && !room_art_measuring()) {
        // Bring the lower stones down to the floor of the blocked channel.
        for (int y = 55; y < 63; y++) {
            int inset = (y - 55) * 2;
            for (int x = 89 + inset; x < 143 - inset; x++) {
                pixel(x, y, background[(y - 13) * SCREEN_W + x]);
            }
        }
    }
    if (room == ZORK3_GREAT_DOOR && !room_art_measuring() && zork3_great_door_cleft_open()) {
        // Fit the cleft artwork into the masonry beside the iron door.
        for (int y = 15; y < 89; y++) {
            for (int x = 225; x < SCREEN_W; x++) {
                int source_x = 203 + (x - 225) * 2;
                pixel(x, y, art_z3_great_door_cleft[(y - 5) * SCREEN_W + source_x]);
            }
        }
    }
    if (room == ZORK3_HIGH_ARCH) {
        const SceneSprite *moss = &ArtHighArchMossPatch;
        draw_room_item(ZORK3_MOSS_AND_LICHEN, moss, item_bounds(moss, (ScenePoint){89, 73}),
                       false, focused == ZORK3_MOSS_AND_LICHEN);
    }
    draw_z3_beam(room, targets);
    draw_jewel_room_door(room, focused);
    if (room == ZORK3_PUZZLE_ENTRANCE && !room_art_measuring()) draw_puzzle_entrance_sandstone();
    // Only Zork III has the blurred east exit in this shared cave.
    if (room == ZORK3_ROOM_8)
        draw_scaled_scene_sprite(&ArtRoom8ExitBlurred, 188, 26, 49, 52);
    if (room == ZORK3_KEY_ROOM) draw_z3_manhole(focused);
    if (room == ZORK3_PARAPET && !room_art_measuring()) draw_z3_parapet();
    if (room == ZORK3_MIRROR_INTERIOR) draw_z3_mirror_cues();
    if (room == ZORK3_ENGRAVINGS_ROOM) draw_z3_secret_door();
    if (room == ZORK3_SCENIC_VISTA) {
        static const SceneSprite *const indicators[] = {
            [VISTA_UNKNOWN] = &ArtVistaIndicatorUnknown,
            [VISTA_I] = &ArtVistaIndicatorI,
            [VISTA_II] = &ArtVistaIndicatorII,
            [VISTA_III] = &ArtVistaIndicatorIII,
            [VISTA_IV] = &ArtVistaIndicatorIV,
        };
        uint8_t value = visual_state_vista();
        if (value <= VISTA_IV) {
            const SceneSprite *glyph = indicators[value];
            draw_masked_pixels(39 - glyph->width / 2, 35 - glyph->height / 2,
                               glyph->width, glyph->height, glyph->pixels, false);
        }
    }
    if (room == ZORK3_FLATHEAD_OCEAN_181 && in_scene(targets, ZORK3_VIKING_SHIP)) {
        const SceneSprite *sailor = &ArtSailorEncounter;
        // The bow is the raised left stem. The sailor looks out to sea.
        ground_shadow(35 - sailor->width / 2 + sailor->width / 8, 53,
                      sailor->width * 3 / 4);
        draw_masked_pixels(35 - sailor->width / 2, 56 - sailor->height,
                           sailor->width, sailor->height, sailor->pixels, true);
    }
    return false;
}

static FigureView zork3_figure_view(unsigned object, unsigned room, unsigned parent) {
    (void)room;
    (void)parent;
    return object == ZORK3_CLIFF_MAN ? FIGURE_SHOWN : FIGURE_IF_PRESENT;
}

static void zork3_figures(unsigned room, const Targets *targets, unsigned focused) {
    draw_z3_unfinished_museum(room, targets, focused);
    draw_z3_prison_master(room, targets, focused);
    draw_z3_guardians(room, focused);
    draw_z3_cliff_rope(room, targets);
}

static void zork3_props(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    draw_z3_jewel_display(room, background, targets, focused);
}

static bool zork3_target_anchor(unsigned room, const Targets *targets, unsigned focused) {
    if (focused == ZORK3_DUNGEON_MASTER_11 && in_scene(targets, ZORK3_DUNGEON_MASTER_11) &&
        (room == ZORK3_PRISON_CELL || room == ZORK3_PRISON_CELL_ALT || room == ZORK3_PRISON_CELL_ISOLATED)) {
        unsigned door = room == ZORK3_PRISON_CELL       ? ZORK3_CELL_DOOR
                        : room == ZORK3_PRISON_CELL_ALT ? ZORK3_CELL_DOOR_ALT
                                                        : ZORK3_CELL_DOOR_ISOLATED;
        if (room == ZORK3_PRISON_CELL && z_attr(door, ATTR_OPEN)) {
            // He stays in the corridor; through the open doorway he is visible
            // at a distance, so frame that sprite.
            focus_feature_box(ZORK3_DUNGEON_MASTER_11, 220, 32, 16, 29, 3);
        } else {
            // He is outside the shut cell door. The barred window is the only
            // view of him and the place the conversation happens.
            focus_feature_box(ZORK3_DUNGEON_MASTER_11, 203, 15, 32, 17, 3);
        }
        return true;
    }
    if (room == ZORK3_PRISON_CELL && in_scene(targets, focused)) {
        bool open = z_attr(ZORK3_CELL_DOOR, ATTR_OPEN);
        if (focused == ZORK3_CELL_DOOR) {
            if (open) focus_feature_box(ZORK3_CELL_DOOR, 158, 15, 43, 57, 3);
            else focus_feature_box(ZORK3_CELL_DOOR, 191, 15, 42, 54, 3);
            return true;
        }
        if (focused == ZORK3_PARAPET_206 || focused == ZORK3_FLAMING_PIT) {
            if (!open) focus_feature_box(focused, 203, 15, 20, 15, 2);
            else if (focused == ZORK3_PARAPET_206) focus_feature_box(ZORK3_PARAPET_206, 199, 32, 23, 8, 2);
            else focus_feature_box(ZORK3_FLAMING_PIT, 199, 18, 23, 16, 2);
            return true;
        }
    }
    if (room == ZORK3_GUARDIANS_SOUTH && in_scene(targets, focused) &&
        (focused == ZORK3_PANEL_29 || focused == ZORK3_MIRROR)) {
        // The mirror/panel at the north end; room 54 always uses the closed view.
        focus_feature_box(focused, 82, 31, 76, 36, 4);
        return true;
    }
    if (room == ZORK3_HALLWAY_169 && in_scene(targets, focused) &&
        (focused == ZORK3_PANEL_29 || focused == ZORK3_WOODEN_WALL || focused == ZORK3_MIRROR)) {
        if (zork3_mirror_panel_open()) focus_feature_box(focused, 158, 20, 82, 70, 4);
        else focus_feature_box(focused, 82, 31, 76, 36, 4);
        return true;
    }
    if (room == ZORK3_GREAT_DOOR && in_scene(targets, focused)) {
        bool cleft_open = zork3_great_door_cleft_open();
        if (focused == ZORK3_CLEFT) {
            if (cleft_open) focus_feature_box(focused, 224, 15, 16, 74, 4);
            else focus_feature_box(focused, 226, 23, 12, 57, 3);
        } else if (focused == ZORK3_IRON_DOOR) {
            focus_feature_box(focused, 154, 15, 72, 68, 4);
        }
        return true;
    }
    // During the encounter the cloak is worn by the hooded figure; after the
    // figure vanishes, the same object is a loose floor item. The anchor
    // table's figure-sized box only frames it while the wearer is present.
    if (room == ZORK3_LAND_OF_SHADOW_30 && focused == ZORK3_CLOAK && !in_scene(targets, ZORK3_HOODED_FIGURE))
        return true;
    return false;
}

static bool is_dungeon_master(unsigned object) {
    return object == ZORK3_DUNGEON_MASTER_1 || object == ZORK3_DUNGEON_MASTER_11;
}

static const SceneSprite *zork3_figure_pose(unsigned object, unsigned room) {
    (void)room;
    if (object == ZORK3_OLD_MAN && !z_global(ZORK3_OLD_MAN_AWAKE)) return &ArtOldManAsleep;
    if (object == ZORK3_HOODED_FIGURE && story_figure_defenseless()) return &ArtHoodedKneeling;
    return NULL;
}

static bool zork3_figure_spot(unsigned object, unsigned room, bool at_home, ScenePoint *at) {
    (void)at_home;
    if (!is_dungeon_master(object) || room != ZORK3_PARAPET) return false;
    *at = (ScenePoint){54, 89};
    return true;
}

static bool zork3_dark_shadow(unsigned object, unsigned room) {
    return (object == ZORK3_OLD_MAN && room == ZORK3_ENGRAVINGS_ROOM) ||
           (is_dungeon_master(object) && room == ZORK3_PARAPET);
}

// The hooded figure's hood and cloak are framed on its sprite, which kneels
// once the figure is defenseless.
static void zork3_figure_focus(unsigned object, const SceneSprite *pose, ScenePoint top_left, bool mirrored,
                               unsigned focused) {
    if (object != ZORK3_HOODED_FIGURE || (focused != ZORK3_HOOD && focused != ZORK3_CLOAK)) return;
    bool kneeling = pose == &ArtHoodedKneeling;
    bool hood = focused == ZORK3_HOOD;
    int left = hood ? (kneeling ? 10 : 14) : 6;
    int top = hood ? 0 : 8;
    int width = hood ? 10 : (kneeling ? 23 : 21);
    int height = hood ? 12 : (kneeling ? 20 : 28);
    if (mirrored) left = pose->width - left - width;
    focus_feature_box(focused, top_left.x + left - 1, top_left.y + top - 1, width + 2, height + 2, 3);
}

static bool zork3_alternate_item(unsigned object) {
    return object == ZORK3_SWORD_ROCK && z_parent(ZORK3_SWORD) == object;
}

static ItemPlace zork3_place_item(unsigned room, unsigned object, const Targets *targets, ItemBounds *reserved) {
    (void)reserved;
    // The encounter sprite includes the cloak while the hooded figure wears
    // it. Don't also draw a loose cloak at its post-encounter spot.
    if (room == ZORK3_LAND_OF_SHADOW_30 && object == ZORK3_CLOAK && in_scene(targets, ZORK3_HOODED_FIGURE))
        return PLACE_IN_SCENE;
    if (object == ZORK3_TORCH && story_touched(2, object)) return PLACE_ELSEWHERE;
    if (room == ZORK3_KEY_ROOM && object == ZORK3_STRANGE_KEY && story_touched(2, object)) return PLACE_ELSEWHERE;
    return PLACE_DRAW;
}

// With the sword in it, the rock frames the sword and itself separately.
static bool zork3_draw_placed(unsigned room, unsigned object, const SceneSprite *art, ScenePoint at, bool shadow,
                              unsigned focused, ItemBounds *bounds) {
    (void)room;
    if (object != ZORK3_SWORD_ROCK || z_parent(ZORK3_SWORD) != object) return false;
    draw_room_item(object, art, *bounds, shadow, false);
    if (focused == ZORK3_SWORD)
        focus_feature_box(focused, at.x - 8, bounds->y - 1, 19, 34, 3);
    else if (object == focused)
        focus_feature_box(object, bounds->x - 1, at.y - 29, bounds->width + 2, 30, 3);
    return true;
}

// The time machine can't be carried but is drawn on the floor where it stands.
static unsigned zork3_loose_item(unsigned room, unsigned object) {
    (void)room;
    return object == ZORK3_GOLD_MACHINE ? LOOSE_FIXTURE : 0;
}

const RoomArt zork3_room_art = {
    .scenery = zork3_scenery,
    .figure_view = zork3_figure_view,
    .figures = zork3_figures,
    .props = zork3_props,
    .target_anchor = zork3_target_anchor,
    .item_contents = draw_zork3_item_contents,
    .focused_contents = draw_zork3_item_contents,
    .figure_pose = zork3_figure_pose,
    .figure_spot = zork3_figure_spot,
    .dark_shadow = zork3_dark_shadow,
    .figure_focus = zork3_figure_focus,
    .alternate_item = zork3_alternate_item,
    .place_item = zork3_place_item,
    .draw_placed = zork3_draw_placed,
    .loose_item = zork3_loose_item,
};
