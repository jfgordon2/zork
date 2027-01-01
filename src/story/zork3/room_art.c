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
    // What the open chest holds shows in its mouth; the cliffs' chest is farther off.
    if (object == ZORK3_CHEST) {
        bool far = bounds.width < 20;
        draw_held_items(2, object, 0, (ScenePoint){bounds.x + bounds.width / 2, bounds.y + (far ? 8 : 12)},
                        far ? 5 : 8, far ? 7 : 10, far ? 5 : 8, targets, focused);
        // The rope from the cliff top wraps round it once it is tied on.
        if (zork3_chest_tied() && z_global(Z_GLOBAL_LOCATION) == ZORK3_CLIFF_LEDGE)
            draw_scene_film(&ArtCliffRopeBand, 16);
    }
    // The seat, dial and button are drawn as part of the time machine sprite,
    // so frame them wherever the machine itself was placed.
    if (object == ZORK3_GOLD_MACHINE && in_scene(targets, focused)) {
        if (focused == ZORK3_MACHINE_SEAT || focused == ZORK3_SEAT_121)
            focus_feature_box(focused, bounds.x + 26, bounds.y, 26, 14, 3);
        else if (focused == ZORK3_DIAL)
            focus_feature_box(focused, bounds.x + 9, bounds.y + 4, 8, 8, 3);
        else if (focused == ZORK3_BUTTON)
            focus_feature_box(focused, bounds.x + 4, bounds.y + 4, 7, 7, 3);
    }
}

static void draw_z3_jewel_display(unsigned room, const Color *background,
                                  const Targets *targets, unsigned focused) {
    if ((room != ZORK3_JEWEL_947 && room != ZORK3_JEWEL_PRESENT && room != ZORK3_JEWEL_PAST) ||
        !in_scene(targets, ZORK3_PEDESTAL)) return;

    static const unsigned jewels[] = {ZORK3_GOLDEN_RING, ZORK3_KNIFE, ZORK3_SCEPTRE};
    if (background != art_z3_jewel_museum) {
        // Without the cage, the jewels lie in the open on the pedestal's slab.
        static const SceneFilm *const laid[] = {&ArtJewelRoomRing, &ArtJewelRoomKnife, &ArtJewelRoomSceptre};
        // The cage's plaque is fastened to the wall instead, in 947 as in 948.
        if (room != ZORK3_JEWEL_PAST) draw_scene_film(&ArtJewelRoomPlaque, 16);
        for (unsigned i = 0; i < sizeof(jewels) / sizeof(jewels[0]); i++) {
            if (!in_scene(targets, jewels[i]) || z_parent(jewels[i]) != ZORK3_PEDESTAL) continue;
            draw_scene_film(laid[i], 16);
            if (focused == jewels[i]) focus_scene_film(focused, laid[i], 2);
        }
        return;
    }
    static const int8_t shifts[] = {-10, 0, 10};
    enum { center = 133, baseline = 71 };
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
    static const uint8_t bars[] = {115, 116, 117, 126, 127, 128, 139, 140, 141};
    for (int row = baseline - 10; row <= baseline; row++) {
        unsigned source_row = (unsigned)(row - 5);
        for (unsigned i = 0; i < sizeof(bars); i++) {
            unsigned x = bars[i];
            Color sample = background[source_row * SCREEN_W + x];
            pixel(x, row, sample);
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

// The story blocks the beam with whatever lies on the Beam Room's floor and
// names the first thing it finds there. Zero when the beam is whole.
static unsigned beam_blocker(void) {
    for (unsigned object = z_child(ZORK3_BEAM_ROOM), left = z_object_count(); object && left--;
         object = z_sibling(object))
        if (object != ZORK3_PLAYER && z_attr(object, ATTR_PORTABLE)) return object;
    return 0;
}

static void draw_z3_beam(unsigned room, const Targets *targets) {
    if (room == ZORK3_BUTTON_ROOM)
        draw_scene_film(beam_blocker() ? &ArtRedBeamButtonBlocked : &ArtRedBeamButtonClear, 16);
    else if (room == ZORK3_BEAM_ROOM && in_scene(targets, ZORK3_RED_BEAM_OF_LIGHT))
        draw_scene_film(beam_blocker() ? &ArtRedBeamBeamBlocked : &ArtRedBeamBeamClear, 16);
}

// What blocks the beam lies across it, lit where the light strikes its near side.
static void draw_z3_beam_blocker(unsigned room, unsigned focused) {
    if (room != ZORK3_BEAM_ROOM && room != ZORK3_BUTTON_ROOM) return;
    unsigned object = beam_blocker();
    const SceneSprite *art = object ? item_pose(2, object) : NULL;
    if (!art) return;
    if (room == ZORK3_BUTTON_ROOM) {
        // Seen from the side room, it is farther off.
        draw_contents_sprite(object, art, (ScenePoint){143, 58}, 17, 11, false);
        return;
    }
    enum { BEAM_Y = 69 };
    ItemBounds bounds = item_bounds(art, (ScenePoint){120, 74});
    draw_room_item(object, art, bounds, true, object == focused);
    int row = BEAM_Y - bounds.y, col = 0;
    if (row < 0) return;
    while (col < bounds.width / 2 && !(art->pixels[row * art->width + col] & 0x8000)) col++;
    SceneFilm glint = ArtBeamGlintHit; // Struck at 118, 59 as drawn.
    glint.x = (uint8_t)(glint.x + bounds.x + col - 118);
    glint.y = (uint8_t)(glint.y + BEAM_Y - 59);
    draw_scene_film(&glint, 16);
}

static void draw_z3_parapet(void) {
    static const SceneFilm *const pointers[] = {
        &ArtSundialArrowSector1, &ArtSundialArrowSector2, &ArtSundialArrowSector3, &ArtSundialArrowSector4,
        &ArtSundialArrowSector5, &ArtSundialArrowSector6, &ArtSundialArrowSector7, &ArtSundialArrowSector8,
    };
    unsigned selected = zork3_parapet_dial();
    if (selected < 1 || selected > 8) selected = 1;
    draw_scene_film(pointers[selected - 1], 16);
}

// The T-bar turns with the compass arrow carved into it.
static const SceneFilm *mirror_t_bar(void) {
    static const SceneFilm *const bars[] = {
        &ArtMirrorControlsArrow0, &ArtMirrorControlsArrow1, &ArtMirrorControlsArrow2, &ArtMirrorControlsArrow3,
        &ArtMirrorControlsArrow4, &ArtMirrorControlsArrow5, &ArtMirrorControlsArrow6, &ArtMirrorControlsArrow7,
    };
    return bars[zork3_mirror_arrow() & 7];
}

static void draw_z3_mirror_cues(void) {
    draw_scene_film(mirror_t_bar(), 16);
    if (zork3_mirror_pole() == MIRROR_POLE_RAISED) draw_scene_film(&ArtMirrorControlsPoleRaised, 16);
    if (zork3_mirror_pole() == MIRROR_POLE_RESTING) draw_scene_film(&ArtMirrorControlsPoleResting, 16);
    if (zork3_mirror_pine_open()) draw_scene_film(&ArtMirrorControlsPineOpen, 16);
}

static void draw_z3_cliff_rope(unsigned room, const Targets *targets) {
    if (room == ZORK3_CLIFF_TOP && in_scene(targets, ZORK3_ROPE_47) && z_parent(ZORK3_ROPE_47) == room) {
        // Two turns round the tree, then over the lip on the west side.
        draw_scene_film(&ArtCliffRopeCliff, 16);
        focus_scene_film(ZORK3_ROPE_47, &ArtCliffRopeCliff, 4);
    }
    if (room == ZORK3_CLIFF_LEDGE && in_scene(targets, ZORK3_ROPE_137)) {
        // Tied on, the rope's end runs across the ledge to the chest.
        const SceneFilm *rope = zork3_chest_tied()           ? &ArtCliffRopeTied
                                : zork3_cliff_rope_lowered() ? &ArtCliffRopeLowered
                                                             : &ArtCliffRopeRaised;
        draw_scene_film(rope, 16);
        focus_scene_film(ZORK3_ROPE_137, rope, 3);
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
    if (open) draw_scene_film(&ArtKeyRoomManholeShaft, 16);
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

static void draw_z3_museum_doors(unsigned room, const Color *background, unsigned focused) {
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
            const Color *open = background == art_z3_jewel_unfinished ?
                                art_z3_jewel_unfinished_door_open : art_z3_jewel_door_open;
            copy_museum_door(open, 24, 65, museum_west_spans, MUSEUM_WEST_SPANS);
        }
    }
    if (jewel && focused == ZORK3_STONE_DOOR)
        focus_feature_box(ZORK3_STONE_DOOR, 10, 26, 27, 49, 3);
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
                Color stone = background[(y + row - 5) * SCREEN_W + x + col];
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

// The fire pit, seen from the Parapet and through the North Corridor's arch.
static void draw_z3_fire(const Color *background) {
    enum { STEPS = 8, FIRE_SHIFT = 3 };
    static const SceneFilm *const pit[] = {
        &ArtParapetFirePit0, &ArtParapetFirePit1, &ArtParapetFirePit2, &ArtParapetFirePit3,
        &ArtParapetFirePit4, &ArtParapetFirePit5, &ArtParapetFirePit6, &ArtParapetFirePit7,
    };
    static const SceneFilm *const left[] = {
        &ArtParapetFireLeft0, &ArtParapetFireLeft1, &ArtParapetFireLeft2, &ArtParapetFireLeft3,
        &ArtParapetFireLeft4, &ArtParapetFireLeft5, &ArtParapetFireLeft6, &ArtParapetFireLeft7,
    };
    static const SceneFilm *const right[] = {
        &ArtParapetFireRight0, &ArtParapetFireRight1, &ArtParapetFireRight2, &ArtParapetFireRight3,
        &ArtParapetFireRight4, &ArtParapetFireRight5, &ArtParapetFireRight6, &ArtParapetFireRight7,
    };
    static const SceneFilm *const hall[] = {
        &ArtMarbleHallFireGlow0, &ArtMarbleHallFireGlow1, &ArtMarbleHallFireGlow2, &ArtMarbleHallFireGlow3,
        &ArtMarbleHallFireGlow4, &ArtMarbleHallFireGlow5, &ArtMarbleHallFireGlow6, &ArtMarbleHallFireGlow7,
    };
    static const SceneFilm *const hall_open[] = {
        &ArtMarbleOpenFireGlow0, &ArtMarbleOpenFireGlow1, &ArtMarbleOpenFireGlow2, &ArtMarbleOpenFireGlow3,
        &ArtMarbleOpenFireGlow4, &ArtMarbleOpenFireGlow5, &ArtMarbleOpenFireGlow6, &ArtMarbleOpenFireGlow7,
    };
    if (background == art_z3_parapet) {
        unsigned step = scene_loop_step(FIRE_SHIFT) % STEPS;
        draw_scene_film(pit[step], 16);
        draw_scene_film(left[step], 16);
        draw_scene_film(right[step], 16);
    }
    if (background == art_z3_marble_hall) draw_scene_film(hall[scene_loop_step(FIRE_SHIFT) % STEPS], 16);
    if (background == art_z3_marble_hall_prison_open)
        draw_scene_film(hall_open[scene_loop_step(FIRE_SHIFT) % STEPS], 16);
}

// Fog drifting slowly along the Foggy Room's floor.
static void draw_z3_fog(void) {
    enum { STEPS = 8, FOG_SHIFT = 4 };
    static const SceneFilm *const fog[STEPS] = {
        &ArtRoomFogGlow0, &ArtRoomFogGlow1, &ArtRoomFogGlow2, &ArtRoomFogGlow3,
        &ArtRoomFogGlow4, &ArtRoomFogGlow5, &ArtRoomFogGlow6, &ArtRoomFogGlow7,
    };
    draw_scene_film(fog[scene_loop_step(FOG_SHIFT) % STEPS], 16);
}

// Thin mist through the gap in the ruined wall, seen from both sides.
static void draw_z3_mist(const Color *background) {
    enum { STEPS = 8, MIST_SHIFT = 4 };
    static const SceneFilm *const barren[STEPS] = {
        &ArtBarrenMistGlow0, &ArtBarrenMistGlow1, &ArtBarrenMistGlow2, &ArtBarrenMistGlow3,
        &ArtBarrenMistGlow4, &ArtBarrenMistGlow5, &ArtBarrenMistGlow6, &ArtBarrenMistGlow7,
    };
    static const SceneFilm *const cliff[STEPS] = {
        &ArtCliffMistGlow0, &ArtCliffMistGlow1, &ArtCliffMistGlow2, &ArtCliffMistGlow3,
        &ArtCliffMistGlow4, &ArtCliffMistGlow5, &ArtCliffMistGlow6, &ArtCliffMistGlow7,
    };
    if (background == art_z3_barren_area) draw_scene_film(barren[scene_loop_step(MIST_SHIFT) % STEPS], 16);
    if (background == art_cliff_top) draw_scene_film(cliff[scene_loop_step(MIST_SHIFT) % STEPS], 16);
}

// Torchlight from the passage below the secret door flickers on its walls.
static void draw_z3_torchlight(void) {
    enum { STEPS = 16, TORCH_SHIFT = 2 };
    static const uint8_t brightness[STEPS] = {8, 13, 6, 14, 9, 3, 11, 5, 10, 15, 7, 12, 4, 9, 13, 6};
    draw_scene_film(&ArtRoomGlowTorchlight, brightness[scene_loop_step(TORCH_SHIFT) % STEPS]);
}

// The Crystal Grotto's crystals sparkle one at a time, with a rest between.
static void draw_z3_glints(void) {
    enum { STEPS = 32, GLINT_STEPS = 6, BRIGHT_STEPS = 4, GLINT_SHIFT = 2, REACH = 2 };
    static const SceneFilm *const glints[2][BRIGHT_STEPS] = {
        {&ArtCrystalGlintSmall0, &ArtCrystalGlintSmall1, &ArtCrystalGlintSmall2, &ArtCrystalGlintSmall3},
        {&ArtCrystalGlintLarge0, &ArtCrystalGlintLarge1, &ArtCrystalGlintLarge2, &ArtCrystalGlintLarge3},
    };
    static const struct { uint8_t x, y; bool large; } tips[] = {
        {225, 68, true}, {126, 34, true}, {31, 31, true}, {139, 45, false}, {49, 29, false},
    };
    unsigned step = scene_loop_step(GLINT_SHIFT) % STEPS;
    for (unsigned i = 0; i < sizeof(tips) / sizeof(tips[0]); i++, step -= GLINT_STEPS) {
        if (step >= BRIGHT_STEPS) continue; // also once step wraps below zero
        const SceneFilm *glint = glints[tips[i].large][step];
        SceneFilm placed = film_beside(glint, tips[i].x - REACH - glint->x, tips[i].y - REACH - glint->y);
        draw_scene_film(&placed, 16);
    }
}

static bool zork3_scenery(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    draw_z3_fire(background);
    if (background == art_z3_foggy_room) draw_z3_fog();
    draw_z3_mist(background);
    if (background == art_engravings_open) draw_z3_torchlight();
    if (room == ZORK3_CRYSTAL_GROTTO) {
        draw_moss_glow(&ArtRoomGlowGrotto);
        draw_z3_glints();
    }
    if (room == ZORK3_PRISON_CELL && !room_art_measuring()) {
        // Use the same bronze panel as the other cell, with either wooden door state.
        for (int y = 15; y < 53; y++)
            for (int x = 108; x < 150; x++)
                pixel(x, y, art_z3_prison_cell_bronze[(y - 5) * SCREEN_W + x]);
    }
    draw_z3_beam(room, targets);
    draw_z3_museum_doors(room, background, focused);
    if (room == ZORK3_PUZZLE_ENTRANCE) draw_scene_film(&ArtPuzzleShaftSandstone, 16);
    // Only Zork III has the blurred east exit in this shared cave.
    if (room == ZORK3_ROOM_8)
        draw_scaled_scene_sprite(&ArtRoom8ExitBlurred, 188, 26, 49, 52);
    if (room == ZORK3_KEY_ROOM) draw_z3_manhole(focused);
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
    if (room == ZORK3_PARAPET) draw_z3_parapet();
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
    draw_z3_beam_blocker(room, focused);
}

static void zork3_props(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    draw_z3_jewel_display(room, background, targets, focused);
}

static bool in_mirror_hallway(unsigned room) {
    return room == ZORK3_HALLWAY_169 || room == ZORK3_HALLWAY_113 || room == ZORK3_GUARDIANS_SOUTH ||
           room == ZORK3_GUARDIANS_HALL || room == ZORK3_GUARDIANS_NORTH;
}

static bool zork3_target_anchor(unsigned room, const Targets *targets, unsigned focused) {
    if (focused == ZORK3_BRONZE_PLAQUE && (room == ZORK3_JEWEL_947 || room == ZORK3_JEWEL_PRESENT) &&
        z_attr(ZORK3_STEEL_CAGE, ZORK3_ATTR_INVISIBLE) && in_scene(targets, focused)) {
        focus_scene_film(focused, &ArtJewelRoomPlaque, 2);
        return true;
    }
    if (room == ZORK3_MIRROR_INTERIOR && in_scene(targets, focused)) {
        const SceneFilm *bar = mirror_t_bar();
        switch (focused) {
            case ZORK3_T_BAR: focus_scene_film(focused, bar, 3); return true;
            case ZORK3_COMPASS_ARROW: // on the bar's top face
                focus_feature_box(focused, bar->x + 2, bar->y, bar->width - 4, bar->height - 3, 2);
                return true;
            case ZORK3_SHORT_POLE:
                focus_feature_box(focused, 17, zork3_mirror_pole() == MIRROR_POLE_RAISED    ? 29
                                               : zork3_mirror_pole() == MIRROR_POLE_RESTING ? 34
                                                                                            : 39,
                                  16, 50, 3);
                return true;
            case ZORK3_PINE_PANEL:
                if (zork3_mirror_pine_open()) focus_scene_film(focused, &ArtMirrorControlsPineOpen, 4);
                else focus_feature_box(focused, 184, 22, 52, 58, 4);
                return true;
            default: break;
        }
    }
    if (room == ZORK3_ENGRAVINGS_ROOM && z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN) &&
        (focused == ZORK3_ENGRAVINGS_SECRET_DOOR || focused == ZORK3_STAIRS) && in_scene(targets, focused)) {
        if (focused == ZORK3_STAIRS) focus_feature_box(focused, 112, 40, 28, 30, 3);
        else focus_feature_box(focused, 109, 37, 34, 36, 3);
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
    if (in_mirror_hallway(room) && in_scene(targets, focused)) {
        // Anything the story puts at the south end is behind the camera, so it gets no box.
        HallView view = zork3_hall_view(room);
        if (focused == ZORK3_PANEL_29 || focused == ZORK3_MIRROR) {
            if (view == HALL_PANEL_OPEN) focus_feature_box(focused, 161, 15, 39, 73, 4);
            else if (view == HALL_MIRROR) focus_feature_box(focused, 82, 31, 76, 36, 4);
            return true;
        }
        if (focused == ZORK3_WOODEN_WALL) {
            if (view == HALL_WOODEN_WALL) focus_feature_box(focused, 87, 30, 66, 38, 4);
            return true;
        }
        if (focused == ZORK3_STONE_CHANNEL) {
            if (view == HALL_CLEAR) focus_feature_box(focused, 116, 46, 10, 26, 2);
            else focus_feature_box(focused, 115, 64, 10, 15, 2);
            return true;
        }
    }
    if (room == ZORK3_AQUEDUCT_VIEW && focused == ZORK3_AQUEDUCT_156 &&
        !z_global(ZORK3_AQUEDUCT_LINK_OPEN) && in_scene(targets, focused)) {
        focus_feature_box(focused, 60, 23, 59, 46, 4);
        return true;
    }
    if (room == ZORK3_HIGH_ARCH && focused == ZORK3_CHANNEL && !z_global(ZORK3_AQUEDUCT_LINK_OPEN) &&
        in_scene(targets, focused)) {
        focus_feature_box(focused, 70, 72, 150, 18, 4); // what is left of the channel floor
        return true;
    }
    if (room == ZORK3_HIGH_ARCH && focused == ZORK3_AQUEDUCT_156 && !z_global(ZORK3_AQUEDUCT_LINK_OPEN) &&
        in_scene(targets, focused)) {
        focus_feature_box(focused, 20, 24, 64, 67, 4); // the arches still standing
        return true;
    }
    if (room == ZORK3_WATER_SLIDE && !z_global(ZORK3_AQUEDUCT_LINK_OPEN) && in_scene(targets, focused) &&
        (focused == ZORK3_CHANNEL || focused == ZORK3_AQUEDUCT_156)) {
        if (focused == ZORK3_CHANNEL) focus_feature_box(focused, 40, 56, 176, 34, 4); // near floor and descent
        else focus_feature_box(focused, 6, 21, 82, 44, 4); // the arches still standing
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
    if (room == ZORK3_BEAM_ROOM && object == beam_blocker()) return LOOSE_HIDDEN; // drawn across the beam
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
    {ZORK3_CLIFF_TOP, ZORK3_WAYBREAD, ZORK3_CLIFF_TOP, {76, 73}, true, NULL},
    {ZORK3_KEY_ROOM, ZORK3_STRANGE_KEY, ZORK3_KEY_ROOM, {99, 78}, true, NULL}, // beside the manhole
    {ZORK3_LAND_OF_SHADOW_30, ZORK3_CLOAK, ZORK3_LAND_OF_SHADOW_30, {111, 83}, true, NULL},
    {ZORK3_UNDERWATER, ZORK3_SHINY_OBJECT, ZORK3_UNDERWATER, {122, 82}, true, NULL},
    {ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_WARNING_NOTE, ZORK3_PUZZLE_ENTRANCE_ALT, {214, 59}, false, NULL},
    {ZORK3_SCENIC_VISTA, ZORK3_TORCH, ZORK3_SCENIC_VISTA, {204, 46}, false, &ArtVistaTorchMounted},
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
    {ZORK3_PARAPET, ZORK3_LARGE_BUTTON, 111, 58, 18, 13},
    {ZORK3_JEWEL_PRESENT, ZORK3_STEEL_CAGE, 74, 15, 114, 75},
    {ZORK3_FLATHEAD_OCEAN_181, ZORK3_VIKING_SHIP, 30, 41, 36, 19},
    {ZORK3_GUARDIANS_HALL, ZORK3_GUARDIANS, 25, 23, 190, 59},
    {ZORK3_GUARDIANS_SOUTH, ZORK3_GUARDIANS, 50, 27, 141, 39},
    {ZORK3_GUARDIANS_NORTH, ZORK3_GUARDIANS, 46, 28, 149, 44},
    {ZORK3_NARROW_GUARDIANS_EAST, ZORK3_GUARDIANS, 77, 32, 22, 45},
    {ZORK3_NARROW_GUARDIANS_WEST, ZORK3_GUARDIANS, 141, 32, 22, 45},
    {ZORK3_NARROW_STATUES_EAST, ZORK3_GUARDIANS, 103, 34, 34, 22},
    {ZORK3_NARROW_STATUES_WEST, ZORK3_GUARDIANS, 103, 34, 34, 22},
    {ZORK3_PUZZLE_ENTRANCE, ZORK3_STAIRS, 85, 15, 70, 26},
    {ZORK3_NARROW_GUARDIANS_EAST, ZORK3_MIRROR, 146, 17, 72, 72},
    {ZORK3_NARROW_GUARDIANS_EAST, ZORK3_PANEL_29, 146, 17, 72, 72},
    {ZORK3_NARROW_GUARDIANS_WEST, ZORK3_MIRROR, 23, 17, 71, 72},
    {ZORK3_NARROW_GUARDIANS_WEST, ZORK3_PANEL_29, 23, 17, 71, 72},
    {ZORK3_NARROW_STATUES_EAST, ZORK3_MIRROR, 146, 17, 72, 72},
    {ZORK3_NARROW_STATUES_EAST, ZORK3_PANEL_29, 146, 17, 72, 72},
    {ZORK3_NARROW_STATUES_WEST, ZORK3_MIRROR, 23, 17, 71, 72},
    {ZORK3_NARROW_STATUES_WEST, ZORK3_PANEL_29, 23, 17, 71, 72},
    {ZORK3_NARROW_ROOM_8, ZORK3_MIRROR, 146, 17, 72, 72},
    {ZORK3_NARROW_ROOM_8, ZORK3_PANEL_29, 146, 17, 72, 72},
    {ZORK3_NARROW_ROOM_51, ZORK3_MIRROR, 23, 17, 71, 72},
    {ZORK3_NARROW_ROOM_51, ZORK3_PANEL_29, 23, 17, 71, 72},
    {ZORK3_NARROW_ROOM_100, ZORK3_MIRROR, 146, 17, 72, 72},
    {ZORK3_NARROW_ROOM_100, ZORK3_PANEL_29, 146, 17, 72, 72},
    {ZORK3_NARROW_ROOM_178, ZORK3_MIRROR, 146, 17, 72, 72},
    {ZORK3_NARROW_ROOM_178, ZORK3_PANEL_29, 146, 17, 72, 72},
    {ZORK3_NARROW_ROOM_119, ZORK3_MIRROR, 146, 17, 72, 72},
    {ZORK3_NARROW_ROOM_119, ZORK3_PANEL_29, 146, 17, 72, 72},
    {ZORK3_NARROW_ROOM_221, ZORK3_MIRROR, 23, 17, 71, 72},
    {ZORK3_NARROW_ROOM_221, ZORK3_PANEL_29, 23, 17, 71, 72},
    {ZORK3_DUNGEON_ENTRANCE, ZORK3_DUNGEON_DOOR, 48, 26, 65, 63},
    {ZORK3_SCENIC_VISTA, ZORK3_VIEWING_TABLE, 19, 51, 49, 37},
    {ZORK3_SCENIC_VISTA, ZORK3_INDICATOR, 28, 26, 22, 18},
    {ZORK3_BUTTON_ROOM, ZORK3_RED_BUTTON, 201, 46, 9, 9},
    {ZORK3_PARAPET, ZORK3_SUNDIAL, 68, 50, 102, 39},
    {ZORK3_NORTH_CORRIDOR, ZORK3_CELL_DOOR, 45, 24, 31, 40},
    {ZORK3_NORTH_CORRIDOR, ZORK3_PARAPET_206, 89, 48, 105, 7},
    {ZORK3_NORTH_CORRIDOR, ZORK3_FLAMING_PIT, 89, 17, 105, 29},
    {ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_HOLE, 51, 48, 117, 41},
    {ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_STAIRS, 85, 15, 70, 26},
    {ZORK3_PRISON_CELL_ALT, ZORK3_CELL_DOOR_ALT, 193, 15, 38, 52},
    // The compass rose around the hole in each mirror hallway's floor.
    {ZORK3_HALLWAY_113, ZORK3_COMPASS_ROSE, 92, 75, 55, 15},
    {ZORK3_GUARDIANS_SOUTH, ZORK3_COMPASS_ROSE, 92, 76, 55, 15},
    {ZORK3_GUARDIANS_NORTH, ZORK3_COMPASS_ROSE, 92, 73, 56, 16},
    {ZORK3_PRISON_CELL_ALT, ZORK3_BRONZE_DOOR, 108, 15, 42, 39},
    {ZORK3_LADDER_TOP, ZORK3_WOODEN_LADDER, 142, 45, 29, 44},
    {ZORK3_LADDER_TOP, ZORK3_STAIRS, 5, 19, 66, 59},
    {ZORK3_LADDER_BOTTOM, ZORK3_WOODEN_LADDER, 145, 17, 26, 66},
    {ZORK3_SIDE_ROOM, ZORK3_STEEL_DOOR, 189, 17, 28, 64},
    {ZORK3_SIDE_ROOM, ZORK3_STAIRS, 61, 17, 53, 64},
    {ZORK3_SIDE_ROOM_ALT, ZORK3_STEEL_DOOR, 189, 17, 28, 64},
    {ZORK3_SIDE_ROOM_ALT, ZORK3_STAIRS, 61, 17, 53, 64},

    // Selectable scenery drawn directly into the Zork III backgrounds.
    {ZORK3_BEAM_ROOM, ZORK3_RED_BEAM_OF_LIGHT, 102, 67, 37, 5},
    {ZORK3_UNDERWATER, ZORK3_SAND, 40, 74, 163, 15},
    {ZORK3_UNDERWATER, ZORK3_PLANTS_AND_ALGAE, 29, 36, 29, 53},
    {ZORK3_UNDERWATER, ZORK3_LAKE_223, 2, 17, 236, 51},
    {ZORK3_MUSEUM_ENTRANCE, ZORK3_WOODEN_DOOR_82, 90, 20, 62, 45},
    {ZORK3_MUSEUM_ENTRANCE, ZORK3_IRON_DOOR, 28, 23, 29, 42},
    {ZORK3_MUSEUM_ENTRANCE, ZORK3_STONE_DOOR, 195, 23, 27, 41},
    {ZORK3_PARAPET, ZORK3_FLAMING_PIT, 8, 27, 224, 29},
    {ZORK3_PARAPET, ZORK3_PARAPET_206, 2, 59, 236, 28},
    {ZORK3_PRISON_CELL, ZORK3_BRONZE_DOOR, 108, 15, 42, 39},
    {ZORK3_BUTTON_ROOM, ZORK3_STAIRS, 2, 22, 62, 67},
    {ZORK3_JEWEL_PRESENT, ZORK3_BRONZE_PLAQUE, 114, 24, 26, 15},
    {ZORK3_DUNGEON_ENTRANCE, ZORK3_PANEL_147, 71, 42, 18, 19},
    {ZORK3_CRYSTAL_GROTTO, ZORK3_ROCK_STRUCTURE, 4, 30, 40, 59},
    {ZORK3_CRYSTAL_GROTTO, ZORK3_MOSS_AND_LICHEN, 145, 30, 33, 36},
    {ZORK3_DAMP_PASSAGE, ZORK3_RUBBLE, 72, 32, 33, 26},
    {ZORK3_DAMP_PASSAGE, ZORK3_CHANNEL, 40, 60, 158, 30},
    {ZORK3_DAMP_PASSAGE, ZORK3_MOSS_AND_LICHEN, 35, 72, 32, 11}, // moss beside the left channel curb
    {ZORK3_CLIFF_TOP, ZORK3_RUBBLE, 120, 49, 19, 13}, // fallen stones at the foot of the wall
    {ZORK3_CLIFF_TOP, ZORK3_TREE, 25, 17, 91, 44}, // rope-bearing tree and roots
    {ZORK3_CLIFF_TOP, ZORK3_STONE_WALL, 115, 35, 124, 28}, // wall across the back of the clearing
    {ZORK3_CLIFF_TOP, ZORK3_CLIFF_220, 30, 61, 53, 28}, // precipice and exposed rock face on the left
    {ZORK3_BARREN_AREA, ZORK3_RUBBLE, 80, 49, 25, 9}, // fallen blocks at the foot of the wall
    {ZORK3_BARREN_AREA, ZORK3_STONE_WALL, 29, 27, 149, 27}, // standing masonry on both sides of the breach
    {ZORK3_LAKE, ZORK3_LAKE_223, 27, 57, 211, 32},
    // Mark the projecting shelf edge above the path instead of a patch of wall.
    {ZORK3_CLIFF_BASE, ZORK3_LEDGE, 20, 17, 183, 41}, // projecting shelf above the base
    {ZORK3_HAIRPIN_LOOP, ZORK3_RUBBLE, 116, 61, 35, 18}, // loose boulders beside the bend
    {ZORK3_ROYAL_HALL, ZORK3_ROYAL_SEAL, 175, 18, 36, 36},
    {ZORK3_LAND_OF_SHADOW_69, ZORK3_RUBBLE, 143, 42, 23, 15}, // fallen blocks at the foot of the left wall
    {ZORK3_LAND_OF_SHADOW_69, ZORK3_STONE_WALL, 74, 18, 164, 34}, // both standing sections of the wall
    {ZORK3_WEST_SHORE, ZORK3_REEDS, 77, 56, 42, 33},
    {ZORK3_WEST_SHORE, ZORK3_LAKE_223, 2, 47, 127, 42},
    {ZORK3_ENGRAVINGS_ROOM, ZORK3_RUNES, 44, 20, 160, 40},
    {ZORK3_ENGRAVINGS_ROOM, ZORK3_STAIRS, 112, 40, 28, 30},
    {ZORK3_ENGRAVINGS_ROOM, ZORK3_ENGRAVINGS_SECRET_DOOR, 111, 39, 30, 32},
    {ZORK3_NARROW_CORRIDOR, ZORK3_DUNGEON_DOOR, 102, 16, 36, 52},
    {ZORK3_HIGH_ARCH, ZORK3_CHANNEL, 135, 54, 69, 34}, // channel floor between the curbs
    {ZORK3_HIGH_ARCH, ZORK3_AQUEDUCT_156, 22, 26, 108, 63}, // arcades and piers
    {ZORK3_HIGH_ARCH, ZORK3_MOSS_AND_LICHEN, 208, 24, 27, 13}, // moss patches on the right cliff face
    {ZORK3_AQUEDUCT, ZORK3_CHANNEL, 17, 61, 206, 27},
    {ZORK3_AQUEDUCT, ZORK3_AQUEDUCT_156, 64, 31, 111, 40},
    {ZORK3_AQUEDUCT, ZORK3_MOSS_AND_LICHEN, 113, 80, 24, 7}, // moss on the channel paving
    {ZORK3_AQUEDUCT_VIEW, ZORK3_STAIRS, 5, 25, 48, 43},
    {ZORK3_WATER_SLIDE, ZORK3_CHANNEL, 59, 32, 172, 58}, // uphill approach and descending channel
    {ZORK3_WATER_SLIDE, ZORK3_AQUEDUCT_156, 0, 20, 150, 65}, // arches and the short stone curb
    {ZORK3_WATER_SLIDE, ZORK3_MOSS_AND_LICHEN, 219, 70, 20, 20}, // moss on the right curb
    {ZORK3_CLIFF_LEDGE, ZORK3_RUBBLE, 26, 70, 61, 12}, // loose rocks along the back of the ledge
    {ZORK3_CLIFF_LEDGE, ZORK3_LEDGE, 24, 80, 215, 10}, // foreground shelf underfoot
    {ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_220, 28, 34, 211, 46}, // upper rim and exposed cliff face
    {ZORK3_ENDLESS_STAIR, ZORK3_STAIRS, 57, 40, 126, 42},
    {ZORK3_NARROW_CORRIDOR, ZORK3_PANEL_147, 113, 27, 13, 9}, // barred panel in the wooden door
    {ZORK3_HALLWAY_169, ZORK3_COMPASS_ROSE, 92, 76, 55, 15},
    // Jewel Room (947): the cage, its plaque, and the pedestal.
    {ZORK3_JEWEL_947, ZORK3_STEEL_CAGE, 74, 15, 114, 75},
    {ZORK3_JEWEL_947, ZORK3_BRONZE_PLAQUE, 115, 23, 24, 14},
    {ZORK3_JEWEL_947, ZORK3_PEDESTAL, 117, 68, 32, 20},
    {ZORK3_JEWEL_PRESENT, ZORK3_PEDESTAL, 117, 68, 32, 20},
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
    {ZORK3_AQUEDUCT_VIEW, ZORK3_AQUEDUCT_156, 62, 17, 176, 72},
    {ZORK3_JEWEL_PAST, ZORK3_PEDESTAL, 117, 68, 32, 20},
    {ZORK3_SOUTH_CORRIDOR, ZORK3_BRONZE_DOOR, 109, 28, 22, 24},
    {ZORK3_SOUTH_SHORE, ZORK3_LAKE_223, 84, 45, 154, 34},

    // Zork III lake-side stair and water surface.
    {ZORK3_LAKE_SHORE, ZORK3_LAKE_223, 32, 48, 206, 36},
    {ZORK3_LAKE_SHORE, ZORK3_STAIRS, 2, 43, 48, 36},

    // The room inside the mirror has several small, individually selectable props.
    {ZORK3_MIRROR_INTERIOR, ZORK3_MAHOGANY_PANEL, 10, 17, 45, 72},
    {ZORK3_MIRROR_INTERIOR, ZORK3_WHITE_PANEL, 2, 17, 5, 72},
    {ZORK3_MIRROR_INTERIOR, ZORK3_BLACK_PANEL, 121, 27, 58, 42},
    {ZORK3_MIRROR_INTERIOR, ZORK3_COMPASS_ROSE, 93, 75, 54, 15},
    {ZORK3_MIRROR_INTERIOR, ZORK3_STONE_CHANNEL, 113, 78, 14, 12}, // floor channel below the compass depression
    {ZORK3_MIRROR_INTERIOR, ZORK3_WOODEN_BAR, 20, 53, 200, 6},
    {ZORK3_MIRROR_INTERIOR, ZORK3_LONG_POLE, 117, 17, 6, 65},
    {ZORK3_MIRROR_INTERIOR, ZORK3_RED_PANEL, 58, 27, 61, 42},
    {ZORK3_MIRROR_INTERIOR, ZORK3_YELLOW_PANEL, 232, 17, 6, 72},
    {ZORK3_TECHNOLOGY_PAST, ZORK3_WOODEN_DOOR_82, 87, 13, 68, 51},
    {ZORK3_TECHNOLOGY_PRESENT, ZORK3_WOODEN_DOOR_82, 87, 13, 68, 51},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_WOODEN_DOOR_82, 90, 20, 62, 45},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_CLEFT, 0, 23, 24, 41},
    {ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_STAIRS, 20, 83, 205, 8},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_STAIRS, 20, 84, 205, 7},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_IRON_DOOR, 28, 23, 29, 42},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_STONE_DOOR, 195, 23, 27, 41},

    // Zork III floor items and prison landmarks.
    {ZORK3_PRISON_CELL, ZORK3_DUNGEON_MASTER_11, 80, 34, 32, 48},
    {ZORK3_PRISON_CELL_ALT, ZORK3_FLAMING_PIT, 205, 17, 16, 11},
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
