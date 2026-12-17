#include "rules.h"
#include "ids.h"
#include "../../chapter.h"
#include "../../room_art.h"
#include "../../scene_art.h"
#include "../../scenes.h"
#include "../../ui/theme.h"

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

    static const unsigned jewels[] = {ZORK3_GOLDEN_RING, ZORK3_KNIFE, ZORK3_SCEPTRE};
    static const int8_t shifts[] = {-10, 0, 10};
    bool behind_cage = background == art_z3_jewel_museum;
    int center = behind_cage ? 133 : 119;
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
        static const uint8_t bars[] = {115, 116, 117, 126, 127, 128, 139, 140, 141};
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
    // Both views put the beam at the same height above the corridor floor.
    int y = room == ZORK3_BEAM_ROOM ? 69 : 53;
    int left = room == ZORK3_BEAM_ROOM ? 103 : 132;
    int right = room == ZORK3_BEAM_ROOM ? 137 : 156;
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

    unsigned selected = zork3_parapet_dial();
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
    unsigned direction = zork3_mirror_arrow();
    int cx = 120, cy = 77;
    ScenePoint tip = {cx + dx[direction] * 8, cy + dy[direction] * 8};
    scene_segment((ScenePoint){cx, cy}, tip, SCENE_GOLD);
    scene_segment((ScenePoint){tip.x, tip.y}, (ScenePoint){tip.x - dx[direction] - dy[direction],
                  tip.y - dy[direction] + dx[direction]}, SCENE_GOLD);
    scene_segment((ScenePoint){tip.x, tip.y}, (ScenePoint){tip.x - dx[direction] + dy[direction],
                  tip.y - dy[direction] - dx[direction]}, SCENE_GOLD);

    // The short pole's hand grip rises above the rail when it is lifted.
    int pole_top = zork3_mirror_pole_raised() ? 28 : 41;
    int pole_bottom = 55;
    fill(24, pole_top, 2, pole_bottom - pole_top, RGB(149, 98, 56));
    fill(23, pole_top, 4, 2, RGB(207, 161, 103));
    if (zork3_mirror_pine_open()) {
        fill(178, 35, 18, 39, RGB(20, 25, 24));
        fill(176, 34, 2, 41, RGB(164, 116, 70));
        scene_segment((ScenePoint){179, 73}, (ScenePoint){194, 68}, RGB(101, 71, 48));
        scene_segment((ScenePoint){194, 68}, (ScenePoint){194, 38}, RGB(101, 71, 48));
    }
}

static void draw_z3_cliff_rope(unsigned room, const Targets *targets) {
    if (room == ZORK3_CLIFF_TOP && in_scene(targets, ZORK3_ROPE_47) && z_parent(ZORK3_ROPE_47) == room) {
        // Wrap the tree and lead the rope over the lip on the west side.
        scene_segment((ScenePoint){62, 58}, (ScenePoint){36, 66}, RGB(75, 49, 31));
        scene_segment((ScenePoint){62, 57}, (ScenePoint){36, 65}, RGB(224, 177, 116));
        draw_hanging_rope(36, 65, 89);
        focus_feature_box(ZORK3_ROPE_47, 33, 54, 32, 36, 4);
    }
    if (room == ZORK3_CLIFF_LEDGE && in_scene(targets, ZORK3_ROPE_137)) {
        int end = zork3_cliff_rope_lowered() ? 87 : 78;
        scene_segment((ScenePoint){88, 24}, (ScenePoint){80, 29}, RGB(224, 177, 116));
        scene_segment((ScenePoint){80, 29}, (ScenePoint){75, 34}, RGB(224, 177, 116));
        draw_hanging_rope(75, 34, end);
        focus_feature_box(ZORK3_ROPE_137, 72, 21, 19, end - 20, 3);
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

static void draw_z3_museum_exhibits(unsigned room, const Targets *targets, unsigned focused) {
    if (room != ZORK3_TECHNOLOGY_PAST && room != ZORK3_TECHNOLOGY_947 &&
        room != ZORK3_TECHNOLOGY_PRESENT) return;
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
        static const uint8_t radii[] = {5, 10, 13, 14, 13, 10, 5};
        for (unsigned row = 0; row < sizeof(radii); row++) {
            int radius = radii[row];
            fill(124 - radius, 74 + (int)row, radius * 2 + 1, 1, RGB(24, 27, 25));
            if (row > 0 && row < 6)
                fill(124 - radius + 2, 74 + (int)row, radius * 2 - 3, 1, RGB(15, 19, 19));
        }
    }
    const SceneSprite *cover = &ArtKeyRoomManholeCover;
    ScenePoint at = open ? (ScenePoint){154, 85} : (ScenePoint){124, 82};
    draw_room_item(ZORK3_MANHOLE_COVER, cover, item_bounds(cover, at), false, focused == ZORK3_MANHOLE_COVER);
}

// Spans use background coordinates. The last span continues to the sill.
// Museum entrance spans include the fitted arch and closed wooden door.
static void copy_museum_door(const Color *source, int top, int bottom,
                             const uint8_t (*spans)[2], unsigned count) {
    for (int y = top; y <= bottom; y++) {
        unsigned row = (unsigned)(y - top);
        if (row >= count) row = count - 1;
        for (int x = spans[row][0]; x <= spans[row][1]; x++)
            pixel(x, y + 5, source[y * SCREEN_W + x]);
    }
}

static const uint8_t museum_entrance_spans[][2] = {
    {94, 145}, {93, 146}, {92, 147}, {91, 148}, {91, 149}, {90, 150},
    {89, 151}, {88, 152}, {87, 153}, {87, 154}, {86, 154}, {86, 155},
    {85, 156}, {85, 156}, {84, 157}, {84, 158}, {83, 159}, {83, 159},
    {82, 160}, {82, 160}, {81, 160}, {81, 160}, {81, 161}, {80, 161},
    {80, 161}, {80, 161}, {80, 161}, {80, 161}, {80, 161}, {80, 161},
    {80, 161}, {80, 161}, {80, 161}, {80, 161}, {80, 161}, {80, 161},
    {80, 161}, {80, 161}, {80, 161}, {80, 161}, {80, 161}, {80, 161},
    {80, 161}, {80, 161}, {80, 161}, {80, 161}, {80, 161}, {80, 161},
    {80, 161}, {80, 161}, {83, 157}, {85, 154},
};
#define MUSEUM_ENTRANCE_SPANS (sizeof(museum_entrance_spans) / sizeof(*museum_entrance_spans))

static const uint8_t museum_technology_spans[][2] = {
    {116, 125}, {113, 129}, {109, 133}, {106, 135}, {104, 138}, {101, 140},
    {99, 141}, {98, 143}, {96, 144}, {94, 146}, {93, 147}, {92, 149},
    {90, 150}, {89, 152}, {89, 152}, {88, 153}, {88, 153}, {87, 154},
};
#define MUSEUM_TECHNOLOGY_SPANS (sizeof(museum_technology_spans) / sizeof(*museum_technology_spans))

static const uint8_t museum_east_spans[][2] = {
    {211, 211}, {206, 215}, {204, 216}, {202, 217}, {201, 218}, {201, 218},
    {200, 219}, {199, 219}, {199, 220}, {199, 220}, {198, 220},
};
#define MUSEUM_EAST_SPANS (sizeof(museum_east_spans) / sizeof(*museum_east_spans))

static const uint8_t museum_west_spans[][2] = {
    {20, 24}, {19, 26}, {17, 28}, {16, 29}, {16, 29}, {15, 30},
    {14, 31}, {14, 31}, {14, 31}, {13, 32},
};
#define MUSEUM_WEST_SPANS (sizeof(museum_west_spans) / sizeof(*museum_west_spans))

static void draw_z3_museum_doors(unsigned room, unsigned focused) {
    bool entrance = room == ZORK3_MUSEUM_ENTRANCE || room == ZORK3_MUSEUM_ENTRANCE_ALT ||
                    room == ZORK3_MUSEUM_ENTRANCE_PRESENT;
    bool technology = room == ZORK3_TECHNOLOGY_PAST || room == ZORK3_TECHNOLOGY_947 ||
                      room == ZORK3_TECHNOLOGY_PRESENT;
    bool jewel = room == ZORK3_JEWEL_PAST || room == ZORK3_JEWEL_947 || room == ZORK3_JEWEL_PRESENT;
    if (!room_art_measuring()) {
        if (entrance && !z_attr(ZORK3_WOODEN_DOOR_82, ATTR_OPEN))
            copy_museum_door(art_z3_museum_wood_closed, 10, 61, museum_entrance_spans, MUSEUM_ENTRANCE_SPANS);
        if (entrance && z_attr(ZORK3_STONE_DOOR, ATTR_OPEN)) {
            const Color *open = room == ZORK3_MUSEUM_ENTRANCE_PRESENT ?
                                art_z3_museum_cleft_open : art_museum_entrance_open;
            copy_museum_door(open, 23, 60, museum_east_spans, MUSEUM_EAST_SPANS);
        }
        if (technology && !z_attr(ZORK3_WOODEN_DOOR_82, ATTR_OPEN))
            copy_museum_door(art_technology_museum, 8, 58, museum_technology_spans, MUSEUM_TECHNOLOGY_SPANS);
        if (jewel && z_attr(ZORK3_STONE_DOOR, ATTR_OPEN)) {
            const Color *open = room == ZORK3_JEWEL_PAST ?
                                art_z3_jewel_unfinished_door_open : art_z3_jewel_door_open;
            copy_museum_door(open, 24, 65, museum_west_spans, MUSEUM_WEST_SPANS);
        }
    }
    if (jewel && focused == ZORK3_STONE_DOOR)
        focus_feature_box(ZORK3_STONE_DOOR, 12, 28, 28, 52, 3);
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

static void draw_z3_aqueduct_growth(const Color *background, int x, int y, int width, int height) {
    if (room_art_measuring()) return;
    const SceneSprite *art = &ArtHighArchMossPatch;
    int source_y = 0, y_error = 0;
    for (int row = 0; row < height; row++) {
        int source_x = 0, x_error = 0;
        for (int col = 0; col < width; col++) {
            Color growth = art->pixels[source_y * art->width + source_x];
            if (growth & 0x8000) {
                Color stone = background[(y + row - 15) * SCREEN_W + x + col];
                // Let the underlying paving show through the damp growth.
                Color mixed = ((growth & 31) + (stone & 31)) / 2 |
                    ((((growth >> 5) & 31) + ((stone >> 5) & 31)) / 2 << 5) |
                    ((((growth >> 10) & 31) + ((stone >> 10) & 31)) / 2 << 10);
                pixel(x + col, y + row, mixed);
            }
            x_error += art->width;
            while (x_error >= width) { source_x++; x_error -= width; }
        }
        y_error += art->height;
        while (y_error >= height) { source_y++; y_error -= height; }
    }
}

static bool zork3_scenery(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    (void)background;
    if (room == ZORK3_PRISON_CELL && !room_art_measuring()) {
        // Use the same bronze panel as the other cell, with either wooden door state.
        for (int y = 15; y < 53; y++)
            for (int x = 108; x < 150; x++)
                pixel(x, y, art_z3_prison_cell_bronze[(y - 5) * SCREEN_W + x]);
    }
    draw_z3_beam(room, targets);
    draw_z3_museum_doors(room, focused);
    if (room == ZORK3_PUZZLE_ENTRANCE && !room_art_measuring()) draw_puzzle_entrance_sandstone();
    // Only Zork III has the blurred east exit in this shared cave.
    if (room == ZORK3_ROOM_8)
        draw_scaled_scene_sprite(&ArtRoom8ExitBlurred, 188, 26, 49, 52);
    if (room == ZORK3_KEY_ROOM) draw_z3_manhole(focused);
    if (room == ZORK3_DAMP_PASSAGE) {
        // Flatten the moss patches along the channel curbs and the foot of the wall.
        draw_scaled_scene_sprite(&ArtHighArchMossPatch, 33, 73, 18, 8);
        draw_scaled_scene_sprite(&ArtHighArchMossPatch, 184, 76, 20, 7);
        draw_scaled_scene_sprite(&ArtHighArchMossPatch, 105, 54, 16, 7);
    }
    if (room == ZORK3_WATER_SLIDE) {
        // Moss clings to the right curb and lies flat on the worn channel floor.
        draw_scaled_scene_sprite(&ArtHighArchMossPatch, 221, 71, 15, 17);
        draw_scaled_scene_sprite(&ArtHighArchMossPatch, 177, 79, 20, 7);
        draw_scaled_scene_sprite(&ArtHighArchMossPatch, 130, 72, 16, 6);
    }
    if (room == ZORK3_HIGH_ARCH) {
        // Place visible growth on the cliff face beside the channel.
        draw_scaled_scene_sprite(&ArtHighArchMossPatch, 211, 25, 21, 10);
        draw_scaled_scene_sprite(&ArtHighArchMossPatch, 223, 32, 8, 6);
    }
    if (room == ZORK3_AQUEDUCT) {
        // The story describes the channel as covered with slippery moss and lichen.
        // Flatten the growth along the paving and the feet of both channel walls.
        draw_z3_aqueduct_growth(background, 112, 59, 13, 3);
        draw_z3_aqueduct_growth(background, 91, 66, 17, 4);
        draw_z3_aqueduct_growth(background, 137, 68, 19, 4);
        draw_z3_aqueduct_growth(background, 72, 75, 19, 5);
        draw_z3_aqueduct_growth(background, 113, 80, 24, 7);
        draw_z3_aqueduct_growth(background, 159, 77, 22, 6);
        draw_z3_aqueduct_growth(background, 51, 84, 21, 6);
    }
    if (room == ZORK3_PARAPET && !room_art_measuring()) draw_z3_parapet();
    if (room == ZORK3_MIRROR_INTERIOR) draw_z3_mirror_cues();
    if (room == ZORK3_SCENIC_VISTA) {
        static const SceneSprite *const indicators[] = {
            [VISTA_UNKNOWN] = &ArtVistaIndicatorUnknown,
            [VISTA_I] = &ArtVistaIndicatorI,
            [VISTA_II] = &ArtVistaIndicatorII,
            [VISTA_III] = &ArtVistaIndicatorIII,
            [VISTA_IV] = &ArtVistaIndicatorIV,
        };
        uint8_t value = zork3_vista();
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
    draw_z3_museum_exhibits(room, targets, focused);
    draw_z3_prison_master(room, targets, focused);
    draw_z3_guardians(room, focused);
    draw_z3_cliff_rope(room, targets);
}

static void zork3_props(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    draw_z3_jewel_display(room, background, targets, focused);
}

static bool zork3_target_anchor(unsigned room, const Targets *targets, unsigned focused) {
    if (room == ZORK3_ENGRAVINGS_ROOM && z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN) &&
        (focused == ZORK3_ENGRAVINGS_SECRET_DOOR || focused == ZORK3_STAIRS) && in_scene(targets, focused)) {
        if (focused == ZORK3_STAIRS) focus_feature_box(focused, 112, 40, 28, 30, 3);
        else focus_feature_box(focused, 111, 30, 30, 40, 3);
        return true;
    }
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
            if (cleft_open) focus_feature_box(focused, 204, 18, 32, 68, 4);
            else focus_feature_box(focused, 205, 23, 31, 57, 3);
        } else if (focused == ZORK3_IRON_DOOR) {
            focus_feature_box(focused, 148, 15, 57, 66, 4);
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
    if (object == ZORK3_HOODED_FIGURE && zork3_figure_defenseless()) return &ArtHoodedKneeling;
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

static void zork3_place_pose(unsigned room, unsigned object, const Targets *targets,
                             const SceneSprite **art, ScenePoint *at) {
    (void)targets;
    (void)at;
    if (object != ZORK3_CHEST || (room != ZORK3_CLIFF_TOP && room != ZORK3_CLIFF_LEDGE)) return;
    *art = *art == &ArtChestOpen ? &ArtChestCliffOpen : &ArtChestCliffClosed;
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

static const RoomItem zork3_items[] = {
    ART(ZORK3_TORCH, TorchFlame),
    ART(ZORK3_VIAL, VialClear),
    ART(ZORK3_STRANGE_KEY, StrangeKeyOld),
    ART(ZORK3_CLOAK, CloakDiscarded),
    ART(ZORK3_VALUABLES, NewPropsValuables),
    VARIANT(ZORK3_CHEST, ChestClosed, ChestOpen, ITEM_WHEN_OPEN),
    ART(ZORK3_ANCIENT_BOOK, BookWhiteClosed),
    ART(ZORK3_BROKEN_STAFF, BrokenStaffFloor),
    ART(ZORK3_GOLDEN_AMULET, Z3AmuletPendant),
    ART(ZORK3_WAYBREAD, WaybreadPiece),
    ART(ZORK3_GOLDEN_RING, Z3GoldenRingGold),
    ART(ZORK3_SHINY_OBJECT, Z3AmuletPendant),
    ART(ZORK3_GOLD_MACHINE, MachineGold),
    VARIANT(ZORK3_LAMP_126, LanternOff, LanternOn, ITEM_WHEN_LIT),
    ART(ZORK3_HOOD, HoodFloor),
    ART(ZORK3_BROKEN_TIMBER, BrokenTimberFloor),
    ART(ZORK3_BROKEN_LANTERN, BrokenLanternFloor),
    ART(ZORK3_WATER_164, NewPropsWater),
    ART(ZORK3_BURNED_OUT_TORCH, BurnedTorchFloor),
    ART(ZORK3_WARNING_NOTE, GreenNotePaper),
    ART(ZORK3_KNIFE, KnifeJewelledFloor),
    ART(ZORK3_SCEPTRE, SceptreFloor),
    ART(ZORK3_LAMP_185, OilLampFloor),
    VARIANT(ZORK3_SWORD_ROCK, SwordRockEmpty, SwordRockEmbedded, ITEM_WHEN_STORY),
    ART(ZORK3_SWORD, SwordFloor),
    ART(ZORK3_WOODEN_STAFF, StaffFloor),
    ART(ZORK3_GRUE_REPELLENT, RepellentCan),
};

static const ItemPlacement zork3_placements[] = {
    {ZORK3_ENDLESS_STAIR, ZORK3_LAMP_126, ZORK3_ENDLESS_STAIR, {138, 83}, true, NULL},
    {ZORK3_CLIFF_LEDGE, ZORK3_CHEST, ZORK3_CLIFF_LEDGE, {138, 82}, true, NULL},
    {ZORK3_CLIFF_TOP, ZORK3_CHEST, ZORK3_CLIFF_TOP, {101, 83}, true, NULL},
    {ZORK3_CLIFF_TOP, ZORK3_VALUABLES, ZORK3_CLIFF_TOP_MAN, {164, 83}, true, NULL},
    {ZORK3_TECHNOLOGY_PRESENT, ZORK3_GOLD_MACHINE, ZORK3_TECHNOLOGY_PRESENT, {120, 86}, true, NULL},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_GOLD_MACHINE, ZORK3_MUSEUM_ENTRANCE_PRESENT, {142, 84}, true, NULL},
    {ZORK3_JEWEL_PRESENT, ZORK3_GOLD_MACHINE, ZORK3_JEWEL_PRESENT, {39, 86}, true, NULL},
    {ZORK3_JUNCTION, ZORK3_SWORD_ROCK, ZORK3_JUNCTION, {84, 89}, true, NULL},
    {ZORK3_FLATHEAD_OCEAN_181, ZORK3_VIAL, ZORK3_FLATHEAD_OCEAN_181, {174, 85}, true, NULL},
    {ZORK3_CLIFF_TOP, ZORK3_WAYBREAD, ZORK3_CLIFF_TOP, {92, 78}, true, NULL},
    {ZORK3_KEY_ROOM, ZORK3_STRANGE_KEY, ZORK3_KEY_ROOM, {99, 78}, true, NULL}, // beside the manhole
    {ZORK3_LAND_OF_SHADOW_30, ZORK3_CLOAK, ZORK3_LAND_OF_SHADOW_30, {111, 83}, true, NULL},
    {ZORK3_UNDERWATER, ZORK3_SHINY_OBJECT, ZORK3_UNDERWATER, {122, 82}, true, NULL},
    {ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_WARNING_NOTE, ZORK3_PUZZLE_ENTRANCE_ALT, {214, 59}, false, NULL},
    {ZORK3_SCENIC_VISTA, ZORK3_TORCH, ZORK3_SCENIC_VISTA, {204, 46}, false, &ArtVistaTorchMounted},
    {ZORK3_BEAM_ROOM, ZORK3_SWORD, ZORK3_BEAM_ROOM, {120, 71}, false, NULL},
};

static const Encounter zork3_encounters[] = {
    GROUNDED(ZORK3_DUNGEON_MASTER_1, 0, 91, 84, FACE_LEFT, DUNGEON_MASTER, RGB(157, 128, 90), &ArtMasterEncounter),
    GROUNDED(ZORK3_DUNGEON_MASTER_11, 0, 91, 84, FACE_LEFT, DUNGEON_MASTER, RGB(157, 128, 90), &ArtMasterEncounter),
    GROUNDED(ZORK3_OLD_MAN, ZORK3_ENGRAVINGS_ROOM, 68, 86, FACE_RIGHT, OLD_MAN, RGB(170, 133, 97), &ArtOldManAwake),
    GROUNDED(ZORK3_HOODED_FIGURE, 0, 75, 84, FACE_RIGHT, HOODED, RGB(115, 123, 167), &ArtHoodedStanding),
    GROUNDED(ZORK3_CLIFF_TOP_MAN, ZORK3_CLIFF_TOP, 132, 84, FACE_RIGHT, CLIFF_MAN, RGB(169, 123, 79),
             &ArtCliffManAtTop),
    // Story places him at the cliff edge above the player's lower ledge. This
    // small pose stands on the distinct upper shelf and looks down toward them.
    GROUNDED(ZORK3_CLIFF_MAN, ZORK3_CLIFF_LEDGE, 104, 32, FACE_RIGHT, CLIFF_MAN, RGB(169, 123, 79),
             &ArtCliffManLookingDown),
};

static const RoomAnchor zork3_anchors[] = {
    {ZORK3_PARAPET, ZORK3_LARGE_BUTTON, 110, 65, 24, 10},
    {ZORK3_JEWEL_PRESENT, ZORK3_STEEL_CAGE, 74, 15, 114, 75},
    {ZORK3_FLATHEAD_OCEAN_181, ZORK3_VIKING_SHIP, 26, 32, 45, 31},
    {ZORK3_GUARDIANS_HALL, ZORK3_GUARDIANS, 25, 23, 190, 59},
    {ZORK3_GUARDIANS_SOUTH, ZORK3_GUARDIANS, 50, 27, 141, 39},
    {ZORK3_GUARDIANS_NORTH, ZORK3_GUARDIANS, 46, 28, 149, 44},
    {ZORK3_NARROW_GUARDIANS_EAST, ZORK3_GUARDIANS, 70, 20, 99, 47},
    {ZORK3_NARROW_GUARDIANS_WEST, ZORK3_GUARDIANS, 70, 20, 99, 47},
    {ZORK3_NARROW_STATUES_EAST, ZORK3_GUARDIANS, 103, 34, 34, 22},
    {ZORK3_NARROW_STATUES_WEST, ZORK3_GUARDIANS, 103, 34, 34, 22},
    {ZORK3_PUZZLE_ENTRANCE, ZORK3_STAIRS, 85, 15, 70, 26},
    {ZORK3_NARROW_GUARDIANS_EAST, ZORK3_MIRROR, 145, 15, 82, 52},
    {ZORK3_NARROW_GUARDIANS_EAST, ZORK3_PANEL_29, 145, 15, 82, 52},
    {ZORK3_NARROW_GUARDIANS_WEST, ZORK3_MIRROR, 13, 15, 82, 52},
    {ZORK3_NARROW_GUARDIANS_WEST, ZORK3_PANEL_29, 13, 15, 82, 52},
    {ZORK3_NARROW_STATUES_EAST, ZORK3_MIRROR, 145, 15, 82, 52},
    {ZORK3_NARROW_STATUES_EAST, ZORK3_PANEL_29, 145, 15, 82, 52},
    {ZORK3_NARROW_STATUES_WEST, ZORK3_MIRROR, 13, 15, 82, 52},
    {ZORK3_NARROW_STATUES_WEST, ZORK3_PANEL_29, 13, 15, 82, 52},
    {ZORK3_NARROW_ROOM_8, ZORK3_MIRROR, 145, 15, 82, 52},
    {ZORK3_NARROW_ROOM_8, ZORK3_PANEL_29, 145, 15, 82, 52},
    {ZORK3_NARROW_ROOM_51, ZORK3_MIRROR, 13, 15, 82, 52},
    {ZORK3_NARROW_ROOM_51, ZORK3_PANEL_29, 13, 15, 82, 52},
    {ZORK3_NARROW_ROOM_100, ZORK3_MIRROR, 145, 15, 82, 52},
    {ZORK3_NARROW_ROOM_100, ZORK3_PANEL_29, 145, 15, 82, 52},
    {ZORK3_NARROW_ROOM_178, ZORK3_MIRROR, 145, 15, 82, 52},
    {ZORK3_NARROW_ROOM_178, ZORK3_PANEL_29, 145, 15, 82, 52},
    {ZORK3_NARROW_ROOM_119, ZORK3_MIRROR, 145, 15, 82, 52},
    {ZORK3_NARROW_ROOM_119, ZORK3_PANEL_29, 145, 15, 82, 52},
    {ZORK3_NARROW_ROOM_221, ZORK3_MIRROR, 13, 15, 82, 52},
    {ZORK3_NARROW_ROOM_221, ZORK3_PANEL_29, 13, 15, 82, 52},
    {ZORK3_DUNGEON_ENTRANCE, ZORK3_DUNGEON_DOOR, 46, 24, 68, 52},
    {ZORK3_SCENIC_VISTA, ZORK3_VIEWING_TABLE, 19, 51, 49, 37},
    {ZORK3_SCENIC_VISTA, ZORK3_INDICATOR, 28, 26, 22, 18},
    {ZORK3_BUTTON_ROOM, ZORK3_RED_BUTTON, 199, 43, 12, 13},
    {ZORK3_PARAPET, ZORK3_SUNDIAL, 68, 44, 130, 43},
    {ZORK3_NORTH_CORRIDOR, ZORK3_CELL_DOOR, 42, 20, 36, 44},
    {ZORK3_NORTH_CORRIDOR, ZORK3_PARAPET_206, 84, 42, 108, 12},
    {ZORK3_NORTH_CORRIDOR, ZORK3_FLAMING_PIT, 84, 17, 108, 29},
    {ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_HOLE, 60, 50, 100, 41},
    {ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_STAIRS, 85, 15, 70, 26},
    {ZORK3_PRISON_CELL_ALT, ZORK3_CELL_DOOR_ALT, 193, 15, 38, 52},
    // Zork III room 113: the shallow channel and the compass rose around its hole.
    {ZORK3_HALLWAY_113, ZORK3_COMPASS_ROSE, 92, 75, 55, 15},
    {ZORK3_HALLWAY_113, ZORK3_STONE_CHANNEL, 118, 48, 6, 22},
    // The other guardian hallways show the same floor features. 44/224 use the
    // long guardian-hallway art; 54 uses the mirror-hall view.
    {ZORK3_GUARDIANS_HALL, ZORK3_COMPASS_ROSE, 70, 72, 104, 19},
    {ZORK3_GUARDIANS_HALL, ZORK3_STONE_CHANNEL, 118, 48, 6, 22},
    {ZORK3_GUARDIANS_SOUTH, ZORK3_COMPASS_ROSE, 92, 76, 55, 15},
    {ZORK3_GUARDIANS_SOUTH, ZORK3_STONE_CHANNEL, 117, 66, 6, 11},
    {ZORK3_GUARDIANS_NORTH, ZORK3_COMPASS_ROSE, 70, 72, 104, 19},
    {ZORK3_GUARDIANS_NORTH, ZORK3_STONE_CHANNEL, 118, 48, 6, 22},
    {ZORK3_PRISON_CELL_ALT, ZORK3_BRONZE_DOOR, 108, 15, 42, 39},
    {ZORK3_LADDER_TOP, ZORK3_WOODEN_LADDER, 158, 59, 37, 31},
    {ZORK3_LADDER_TOP, ZORK3_STAIRS, 5, 19, 66, 59},
    {ZORK3_LADDER_BOTTOM, ZORK3_WOODEN_LADDER, 137, 23, 39, 63},
    {ZORK3_SIDE_ROOM, ZORK3_STEEL_DOOR, 179, 23, 39, 57},
    {ZORK3_SIDE_ROOM, ZORK3_STAIRS, 49, 35, 65, 52},
    {ZORK3_SIDE_ROOM_ALT, ZORK3_STEEL_DOOR, 179, 23, 39, 57},
    {ZORK3_SIDE_ROOM_ALT, ZORK3_STAIRS, 49, 35, 65, 52},

    // Selectable scenery drawn directly into the Zork III backgrounds.
    {ZORK3_BEAM_ROOM, ZORK3_RED_BEAM_OF_LIGHT, 101, 67, 38, 3},
    {ZORK3_UNDERWATER, ZORK3_FISH, 126, 75, 12, 8},
    {ZORK3_UNDERWATER, ZORK3_SAND, 9, 62, 222, 27},
    {ZORK3_UNDERWATER, ZORK3_PLANTS_AND_ALGAE, 5, 48, 230, 35},
    {ZORK3_UNDERWATER, ZORK3_LAKE_223, 10, 35, 220, 38},
    {ZORK3_MUSEUM_ENTRANCE, ZORK3_ROBOT, 183, 47, 27, 30},
    {ZORK3_MUSEUM_ENTRANCE, ZORK3_WOODEN_DOOR_82, 90, 20, 62, 45},
    {ZORK3_MUSEUM_ENTRANCE, ZORK3_IRON_DOOR, 28, 23, 29, 42},
    {ZORK3_MUSEUM_ENTRANCE, ZORK3_STONE_DOOR, 195, 23, 27, 41},
    {ZORK3_PARAPET, ZORK3_FLAMING_PIT, 8, 27, 224, 29},
    {ZORK3_PARAPET, ZORK3_PARAPET_206, 4, 65, 232, 20},
    {ZORK3_PRISON_CELL, ZORK3_BRONZE_DOOR, 108, 15, 42, 39},
    {ZORK3_BUTTON_ROOM, ZORK3_STAIRS, 0, 28, 57, 61},
    {ZORK3_JEWEL_PRESENT, ZORK3_MACHINE_SEAT, 102, 59, 26, 16},
    {ZORK3_JEWEL_PRESENT, ZORK3_BRONZE_PLAQUE, 114, 24, 26, 15},
    {ZORK3_DUNGEON_ENTRANCE, ZORK3_WOODEN_WALL, 8, 34, 57, 44},
    {ZORK3_DUNGEON_ENTRANCE, ZORK3_PANEL_147, 71, 42, 18, 19},
    {ZORK3_CRYSTAL_GROTTO, ZORK3_ROCK_STRUCTURE, 10, 30, 67, 46},
    {ZORK3_CRYSTAL_GROTTO, ZORK3_MOSS_AND_LICHEN, 140, 51, 34, 19},
    {ZORK3_DAMP_PASSAGE, ZORK3_RUBBLE, 68, 26, 43, 34},
    {ZORK3_DAMP_PASSAGE, ZORK3_CHANNEL, 40, 60, 158, 30},
    {ZORK3_DAMP_PASSAGE, ZORK3_MOSS_AND_LICHEN, 33, 73, 18, 8}, // moss beside the left channel curb
    {ZORK3_CLIFF_TOP, ZORK3_RUBBLE, 120, 49, 19, 13}, // fallen stones at the foot of the wall
    {ZORK3_CLIFF_TOP, ZORK3_TREE, 43, 15, 53, 46}, // rope-bearing tree and roots
    {ZORK3_CLIFF_TOP, ZORK3_STONE_WALL, 115, 35, 124, 28}, // wall across the back of the clearing
    {ZORK3_CLIFF_TOP, ZORK3_CLIFF_220, 26, 59, 48, 31}, // precipice and exposed rock face on the left
    {ZORK3_BARREN_AREA, ZORK3_RUBBLE, 77, 50, 27, 11}, // fallen blocks at the foot of the wall
    {ZORK3_BARREN_AREA, ZORK3_STONE_WALL, 29, 27, 149, 27}, // standing masonry on both sides of the breach
    {ZORK3_LAKE, ZORK3_STAIRS, 183, 57, 43, 31},
    {ZORK3_LAKE, ZORK3_LAKE_223, 9, 45, 206, 35},
    // Mark the projecting shelf edge above the path instead of a patch of wall.
    {ZORK3_CLIFF_BASE, ZORK3_LEDGE, 25, 32, 165, 27}, // projecting shelf above the base
    {ZORK3_HAIRPIN_LOOP, ZORK3_RUBBLE, 116, 61, 35, 18}, // loose boulders beside the bend
    {ZORK3_ROYAL_HALL, ZORK3_ROYAL_SEAL, 175, 20, 42, 36},
    {ZORK3_LAND_OF_SHADOW_69, ZORK3_RUBBLE, 143, 42, 23, 15}, // fallen blocks at the foot of the left wall
    {ZORK3_LAND_OF_SHADOW_69, ZORK3_STONE_WALL, 74, 18, 164, 34}, // both standing sections of the wall
    {ZORK3_WEST_SHORE, ZORK3_REEDS, 60, 66, 34, 21},
    {ZORK3_WEST_SHORE, ZORK3_LAKE_223, 8, 45, 126, 32},
    {ZORK3_NARROW_GUARDIANS_EAST, ZORK3_PANEL_147, 13, 30, 55, 38},
    {ZORK3_NARROW_GUARDIANS_WEST, ZORK3_DUNGEON_DOOR, 13, 30, 55, 38},
    {ZORK3_ENGRAVINGS_ROOM, ZORK3_RUNES, 41, 23, 62, 32},
    {ZORK3_ENGRAVINGS_ROOM, ZORK3_STAIRS, 112, 40, 28, 30},
    {ZORK3_ENGRAVINGS_ROOM, ZORK3_ENGRAVINGS_SECRET_DOOR, 111, 30, 30, 40},
    {ZORK3_NARROW_CORRIDOR, ZORK3_DUNGEON_DOOR, 102, 16, 36, 52},
    {ZORK3_HIGH_ARCH, ZORK3_CHANNEL, 135, 54, 69, 34}, // channel floor between the curbs
    {ZORK3_HIGH_ARCH, ZORK3_AQUEDUCT_156, 24, 15, 124, 75}, // arcades and piers
    {ZORK3_HIGH_ARCH, ZORK3_MOSS_AND_LICHEN, 211, 25, 21, 13}, // moss patches on the right cliff face
    {ZORK3_AQUEDUCT, ZORK3_CHANNEL, 17, 61, 206, 27},
    {ZORK3_AQUEDUCT, ZORK3_AQUEDUCT_156, 64, 31, 111, 40},
    {ZORK3_AQUEDUCT, ZORK3_MOSS_AND_LICHEN, 113, 80, 24, 7}, // moss on the channel paving
    {ZORK3_AQUEDUCT_VIEW, ZORK3_STAIRS, 5, 25, 48, 43},
    {ZORK3_WATER_SLIDE, ZORK3_CHANNEL, 59, 32, 172, 58}, // uphill approach and descending channel
    {ZORK3_WATER_SLIDE, ZORK3_AQUEDUCT_156, 0, 20, 150, 65}, // arches and the short stone curb
    {ZORK3_WATER_SLIDE, ZORK3_MOSS_AND_LICHEN, 221, 71, 15, 17}, // moss sprite on the right curb
    {ZORK3_CLIFF_LEDGE, ZORK3_RUBBLE, 26, 70, 61, 12}, // loose rocks along the back of the ledge
    {ZORK3_CLIFF_LEDGE, ZORK3_LEDGE, 24, 80, 215, 10}, // foreground shelf underfoot
    {ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_220, 28, 34, 211, 46}, // upper rim and exposed cliff face
    {ZORK3_ENDLESS_STAIR, ZORK3_STAIRS, 50, 40, 120, 48},
    {ZORK3_SOUTH_SHORE, ZORK3_STAIRS, 6, 36, 76, 51},
    {ZORK3_NARROW_CORRIDOR, ZORK3_PANEL_147, 112, 26, 16, 12}, // barred panel in the wooden door
    {ZORK3_HALLWAY_169, ZORK3_PANEL_29, 165, 25, 28, 42},
    {ZORK3_HALLWAY_169, ZORK3_WOODEN_WALL, 165, 25, 28, 42},
    {ZORK3_HALLWAY_169, ZORK3_COMPASS_ROSE, 92, 76, 55, 15},
    {ZORK3_HALLWAY_169, ZORK3_MIRROR, 165, 25, 28, 42},
    {ZORK3_HALLWAY_169, ZORK3_STONE_CHANNEL, 117, 66, 6, 11},
    // Jewel Room (947): the cage, its plaque, and the pedestal.
    {ZORK3_JEWEL_947, ZORK3_STEEL_CAGE, 74, 15, 114, 75},
    {ZORK3_JEWEL_947, ZORK3_BRONZE_PLAQUE, 115, 23, 24, 14},
    {ZORK3_JEWEL_947, ZORK3_PEDESTAL, 115, 69, 36, 21},
    {ZORK3_JEWEL_PRESENT, ZORK3_PEDESTAL, 115, 69, 36, 21},
    // Land of Shadow clifftop: the ruined north wall and the rubble crossing.
    {ZORK3_LAND_OF_SHADOW_170, ZORK3_STONE_WALL, 2, 18, 32, 17}, // standing masonry at the left edge
    {ZORK3_LAND_OF_SHADOW_170, ZORK3_RUBBLE, 10, 37, 19, 12}, // fallen blocks below the wall
    // Museum Entrance: west iron door, open north wooden door, east stone door.
    {ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_IRON_DOOR, 28, 23, 29, 42},
    {ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_WOODEN_DOOR_82, 90, 20, 62, 45},
    {ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_STONE_DOOR, 195, 23, 27, 41},
    // Technology Museum: grey machine, black machine, open wooden door.
    {ZORK3_TECHNOLOGY_947, ZORK3_WOODEN_DOOR_82, 87, 13, 68, 51},
    // Aqueduct View: the aqueduct arches across the east side.
    {ZORK3_AQUEDUCT_VIEW, ZORK3_AQUEDUCT_156, 115, 15, 125, 70},
    {ZORK3_JEWEL_PAST, ZORK3_PEDESTAL, 105, 60, 31, 13},
    {ZORK3_JEWEL_PAST, ZORK3_ROBOT, 41, 54, 35, 26},
    {ZORK3_SOUTH_CORRIDOR, ZORK3_BRONZE_DOOR, 91, 28, 58, 33},
    {ZORK3_SOUTH_SHORE, ZORK3_LAKE_223, 128, 32, 109, 44},
    {ZORK3_LAKE, ZORK3_FISH, 119, 63, 25, 12},
    {ZORK3_MINE_DEAD_END, ZORK3_LADDER, 119, 50, 22, 20},

    // Zork III lake-side stair and water surface.
    {ZORK3_LAKE_SHORE, ZORK3_LAKE_223, 51, 33, 127, 50},
    {ZORK3_LAKE_SHORE, ZORK3_STAIRS, 0, 45, 72, 46},

    // The room inside the mirror has several small, individually selectable props.
    {ZORK3_MIRROR_INTERIOR, ZORK3_SHORT_POLE, 18, 40, 14, 18},
    {ZORK3_MIRROR_INTERIOR, ZORK3_MAHOGANY_PANEL, 10, 22, 48, 58},
    {ZORK3_MIRROR_INTERIOR, ZORK3_WHITE_PANEL, 3, 17, 10, 68},
    {ZORK3_MIRROR_INTERIOR, ZORK3_PINE_PANEL, 184, 22, 52, 58},
    {ZORK3_MIRROR_INTERIOR, ZORK3_BLACK_PANEL, 121, 27, 58, 42},
    {ZORK3_MIRROR_INTERIOR, ZORK3_COMPASS_ROSE, 93, 75, 54, 15},
    {ZORK3_MIRROR_INTERIOR, ZORK3_STONE_CHANNEL, 113, 78, 14, 12}, // floor channel below the compass depression
    {ZORK3_MIRROR_INTERIOR, ZORK3_COMPASS_ARROW, 113, 70, 14, 14},
    {ZORK3_MIRROR_INTERIOR, ZORK3_WOODEN_BAR, 20, 50, 200, 9},
    {ZORK3_MIRROR_INTERIOR, ZORK3_T_BAR, 106, 72, 28, 11},
    {ZORK3_MIRROR_INTERIOR, ZORK3_LONG_POLE, 114, 17, 12, 62},
    {ZORK3_MIRROR_INTERIOR, ZORK3_RED_PANEL, 58, 27, 61, 42},
    {ZORK3_MIRROR_INTERIOR, ZORK3_YELLOW_PANEL, 228, 17, 10, 68},
    {ZORK3_TECHNOLOGY_PAST, ZORK3_ROBOT, 175, 44, 39, 31},
    {ZORK3_TECHNOLOGY_PAST, ZORK3_WOODEN_DOOR_82, 87, 13, 68, 51},
    {ZORK3_TECHNOLOGY_PRESENT, ZORK3_ROBOT, 175, 44, 39, 31},
    {ZORK3_TECHNOLOGY_PRESENT, ZORK3_WOODEN_DOOR_82, 87, 13, 68, 51},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_ROBOT, 175, 44, 39, 31},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_WOODEN_DOOR_82, 90, 20, 62, 45},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_CLEFT, 0, 23, 24, 41},
    {ZORK3_MUSEUM_ENTRANCE, ZORK3_STAIRS, 20, 83, 205, 8},
    {ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_STAIRS, 20, 83, 205, 8},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_STAIRS, 20, 84, 205, 7},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_IRON_DOOR, 28, 23, 29, 42},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_STONE_DOOR, 195, 23, 27, 41},

    // Zork III floor items and prison landmarks.
    {ZORK3_PRISON_CELL, ZORK3_DUNGEON_MASTER_11, 80, 34, 32, 48},
    {ZORK3_PRISON_CELL_ALT, ZORK3_FLAMING_PIT, 177, 52, 50, 34},
};

static const ItemIcon zork3_icons[] = {
    {ZORK3_VIAL, VIAL, SCENE_TEAL},
    {ZORK3_HOOD, HOOD, SCENE_TEAL},
    {ZORK3_CLOAK, CLOAK, SCENE_TEAL},
};

const RoomArt zork3_room_art = {
    .anchors = zork3_anchors,
    .anchor_count = sizeof(zork3_anchors) / sizeof(zork3_anchors[0]),
    .encounters = zork3_encounters,
    .encounter_count = sizeof(zork3_encounters) / sizeof(zork3_encounters[0]),
    .items = zork3_items,
    .item_count = sizeof(zork3_items) / sizeof(zork3_items[0]),
    .placements = zork3_placements,
    .placement_count = sizeof(zork3_placements) / sizeof(zork3_placements[0]),
    .icons = zork3_icons,
    .icon_count = sizeof(zork3_icons) / sizeof(zork3_icons[0]),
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
    .place_pose = zork3_place_pose,
    .draw_placed = zork3_draw_placed,
    .loose_item = zork3_loose_item,
};
