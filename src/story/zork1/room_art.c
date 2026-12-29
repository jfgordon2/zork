#include "rules.h"
#include "ids.h"
#include "../../chapter.h"
#include "../../room_art.h"
#include "../../scene_art.h"
#include "../../scenes.h"
#include "../../ui/theme.h"
#include "../../ui/widgets.h"

// Zork I's additions to a room scene: the trophy case, the grating, the dam
// controls, the boat seen from inside, and what containers hold.

// The torch and screwdriver lie across the basket's mouth at fixed spots.
// Anything else sits in the mouth, behind the front rim 10 rows above the
// base: the coal going down, the diamond coming up, or whatever else is
// loaded. These are drawn after the tools so a treasure stays in view, and a
// fifth item and later stack a little higher.
static void draw_shaft_basket_contents(int center, int baseline, const Targets *targets, unsigned focused) {
    if (z_parent(ZORK1_TORCH) == ZORK1_SHAFT_BASKET && in_scene(targets, ZORK1_TORCH)) {
        const SceneSprite *art = item_pose(0, ZORK1_TORCH);
        draw_room_item(ZORK1_TORCH, art, item_bounds(art, (ScenePoint){center + 5, baseline - 8}), false,
                       focused == ZORK1_TORCH);
    }
    if (z_parent(ZORK1_SCREWDRIVER) == ZORK1_SHAFT_BASKET && in_scene(targets, ZORK1_SCREWDRIVER)) {
        const SceneSprite *art = item_pose(0, ZORK1_SCREWDRIVER);
        int lift = z_parent(ZORK1_SHAFT_BASKET) == ZORK1_DRAFTY_ROOM ? 11 : 10;
        draw_room_item(ZORK1_SCREWDRIVER, art, item_bounds(art, (ScenePoint){center - 6, baseline - lift}), false,
                       focused == ZORK1_SCREWDRIVER);
    }
    // The middle slots sit one pixel right of the basket's centre so L/R
    // focus reaches the basket before what it holds.
    static const int8_t slot_x[] = {1, -6, 6, 1};
    unsigned slot = 0;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned child = targets->id[i];
        if (z_parent(child) != ZORK1_SHAFT_BASKET || child == ZORK1_TORCH || child == ZORK1_SCREWDRIVER) continue;
        const SceneSprite *art = item_pose(0, child);
        if (!art) continue;
        ScenePoint at = {center + slot_x[slot & 3], baseline - 10 - (int)(slot >> 2) * 2};
        draw_contents_sprite(child, art, at, 11, 11, child == focused);
        slot++;
    }
}

static void draw_zork1_item_contents(unsigned object, ItemBounds bounds,
                                     const Targets *targets, unsigned focused) {
    int center = bounds.x + bounds.width / 2, baseline = bounds.y + bounds.height;
    if (object == ZORK1_COFFIN && z_parent(ZORK1_SCEPTRE) == object && in_scene(targets, ZORK1_SCEPTRE)) {
        ScenePoint at = {center - 2, baseline - 9};
        draw_room_item(ZORK1_SCEPTRE, &ArtSceptreInside, item_bounds(&ArtSceptreInside, at), false,
            focused == ZORK1_SCEPTRE);
    }
    // Whatever else lies in the open coffin rests beside the sceptre.
    if (object == ZORK1_COFFIN)
        draw_held_items(0, object, ZORK1_SCEPTRE,
                        (ScenePoint){center + (z_parent(ZORK1_SCEPTRE) == object ? 15 : -12), baseline - 11}, 10, 9, 7,
                        targets, focused);
    if (object == ZORK1_BIRDS_NEST) {
        // Up a Tree the egg has its own place in the nest; the rest sits beside it.
        unsigned egg = z_parent(ZORK1_EGG) == object ? ZORK1_EGG : ZORK1_BROKEN_EGG;
        bool placed = z_parent(object) == ZORK1_UP_A_TREE && z_parent(egg) == object;
        draw_held_items(0, object, placed ? egg : 0, (ScenePoint){center + (placed ? 8 : 0), baseline - 3}, 7, 8, 6,
                        targets, focused);
    }
    if (object == ZORK1_BOTTLE && z_parent(ZORK1_BOTTLE_WATER) == object && focused == ZORK1_BOTTLE_WATER)
        focus_feature_box(focused, bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height + 2, 2);
    if (object == ZORK1_SHAFT_BASKET) draw_shaft_basket_contents(center, baseline, targets, focused);

    if (object == ZORK1_BROWN_SACK || object == ZORK1_EGG || object == ZORK1_BROKEN_EGG || object == ZORK1_RED_BUOY ||
        object == ZORK1_TUBE) {
        for (unsigned i = 0; i < targets->count; i++) {
            unsigned child = targets->id[i];
            if (z_parent(child) != object) continue;
            const SceneSprite *art = item_pose(0, child);
            if (!art) continue;
            if (object == ZORK1_BROWN_SACK && child == ZORK1_GARLIC && z_attr(object, ATTR_OPEN)) {
                // Once opened, the clove is visible on the tabletop beside the sack.
                // Keep its native sprite size so the pre-pickup scene reads clearly.
                ScenePoint at = {center - 16, baseline};
                draw_room_item(child, art, item_bounds(art, at), false, child == focused);
                continue;
            }
            ScenePoint at = {center, baseline - 4};
            unsigned max_width = 9, max_height = 7;
            if (object == ZORK1_BROWN_SACK) {
                at.x += child == ZORK1_GARLIC ? -5 : 5;
                at.y -= 2;
                max_width = 8;
                max_height = 5;
            } else if (object == ZORK1_EGG || object == ZORK1_BROKEN_EGG) {
                at.y -= 3;
                max_width = 9;
                max_height = 7;
            } else if (object == ZORK1_RED_BUOY) {
                at.y -= 2;
                max_width = 8;
                max_height = 8;
            } else {
                at.y -= 1;
                max_width = 9;
                max_height = 5;
            }
            draw_contents_sprite(child, art, at, max_width, max_height, child == focused);
        }
    }
    if (object != ZORK1_MAGIC_BOAT) return;

    // These seats follow the hull, so cargo moves with the boat down the river.
    static const int8_t cargo_x[] = {-10, 0, 9, 3};
    static const int8_t cargo_y[] = {-13, -11, -9, -6};
    unsigned drawn = 0;
    for (unsigned i = 0; i < targets->count && drawn < sizeof(cargo_x); i++) {
        unsigned child = targets->id[i];
        if (z_parent(child) != object) continue;
        const SceneSprite *art = item_pose(0, child);
        if (!art) continue;
        // The full-size tag would cover most of the small hull.
        if (child == ZORK1_TAN_LABEL) art = &ArtBoatLabelTan;
        ScenePoint at = {center + cargo_x[drawn], baseline + cargo_y[drawn]};
        draw_boat_cargo(child, art, at, child == focused);
        drawn++;
    }
}

static void draw_zork1_trophy_case(const Targets *targets, unsigned focused) {
    if (!in_scene(targets, ZORK1_TROPHY_CASE) || z_parent(ZORK1_TROPHY_CASE) != ZORK1_LIVING_ROOM) return;
    unsigned slot = 0;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned object = targets->id[i];
        if (z_parent(object) != ZORK1_TROPHY_CASE) continue;
        if (object == ZORK1_ANCIENT_MAP) continue; // The ancient map has its own full-size case placement.
        const SceneSprite *art = item_pose(0, object);
        if (!art) continue;
        if (slot >= 40) break;
        unsigned column = slot % 8, row = slot / 8;
        draw_contents_sprite(object, art, (ScenePoint){158 + (int)column * 6, 43 - (int)row * 5},
                             5, 4, object == focused);
        slot++;
    }
}

static void draw_grating(unsigned room, const Targets *targets, unsigned focused) {
    if (room == ZORK1_GRATING_CLEARING) {
        if (focused == ZORK1_GRATING && in_scene(targets, ZORK1_GRATING)) {
            if (z_attr(ZORK1_GRATING, ATTR_OPEN)) focus_feature_box(ZORK1_GRATING, 104, 45, 37, 31, 3);
            else focus_feature_box(ZORK1_GRATING, 105, 57, 35, 19, 3);
        }
        if (focused == ZORK1_PILE_OF_LEAVES && in_scene(targets, ZORK1_PILE_OF_LEAVES) &&
            z_parent(ZORK1_PILE_OF_LEAVES) == room && z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE)) {
            report_focused_feature(ZORK1_PILE_OF_LEAVES, 97, 57, 49, 21);
            corners(157, 97, 57, 49, 21, 3);
        }
    } else if (room == ZORK1_GRATING_ROOM && focused == ZORK1_GRATING && in_scene(targets, ZORK1_GRATING)) {
        report_focused_feature(ZORK1_GRATING, 67, 15, 105, 27);
        corners(29, 67, 15, 105, 27, 3);
    }
}

static void draw_shaft_chain(unsigned room) {
    bool raised = z_parent(ZORK1_SHAFT_BASKET) == ZORK1_SHAFT_ROOM;
    // With the basket raised the chain is wound in, so none of it hangs in the
    // room below. Lowered, it runs down the shaft and in through that ceiling.
    if (room == ZORK1_SHAFT_ROOM) draw_scene_film(raised ? &ArtShaftChainRaised : &ArtShaftChainLowered, 16);
    else if (!raised) draw_scene_film(&ArtShaftChainBelow, 16);
}

static void draw_dam_indicator(unsigned focused) {
    draw_scene_film(z_global(ZORK1_DAM_BUTTON_ON) ? &ArtDamBubbleLit : &ArtDamBubbleDark, 16);
    if (focused == ZORK1_GREEN_BUBBLE) focus_feature_box(ZORK1_GREEN_BUBBLE, 114, 57, 12, 10, 3);
}

// The jet from the broken pipe, and its splash where it meets the rising water.
static void draw_pipe_leak(unsigned level) {
    enum { STEPS = 8, LEAK_SHIFT = 2, LEVELS = 11 };
#define JET(level) {&ArtPipeLeakLevel##level##Step0, &ArtPipeLeakLevel##level##Step1, \
                    &ArtPipeLeakLevel##level##Step2, &ArtPipeLeakLevel##level##Step3, \
                    &ArtPipeLeakLevel##level##Step4, &ArtPipeLeakLevel##level##Step5, \
                    &ArtPipeLeakLevel##level##Step6, &ArtPipeLeakLevel##level##Step7}
    static const SceneFilm *const jets[LEVELS][STEPS] = {
        JET(1), JET(2), JET(3), JET(4), JET(5), JET(6), JET(7), JET(8), JET(9), JET(10), JET(11),
    };
#undef JET
    static const SceneFilm *const splashes[STEPS] = {
        &ArtPipeSplashStep0, &ArtPipeSplashStep1, &ArtPipeSplashStep2, &ArtPipeSplashStep3,
        &ArtPipeSplashStep4, &ArtPipeSplashStep5, &ArtPipeSplashStep6, &ArtPipeSplashStep7,
    };
    if (level > LEVELS) return; // the pipe is under water
    unsigned step = scene_loop_step(LEAK_SHIFT) % STEPS;
    draw_scene_film(jets[level - 1][step], 16);
    // The splash was drawn for the highest of these levels, each three rows apart.
    SceneFilm splash = film_beside(splashes[step], 0, 3 * (int)(LEVELS - level));
    draw_scene_film(&splash, 16);
}

static void draw_maintenance_water(const Color *background, unsigned focused) {
    static const SceneFilm *const levels[] = {
        &ArtMaintenanceFloodLevel1, &ArtMaintenanceFloodLevel2, &ArtMaintenanceFloodLevel3,
        &ArtMaintenanceFloodLevel4, &ArtMaintenanceFloodLevel5, &ArtMaintenanceFloodLevel6,
        &ArtMaintenanceFloodLevel7, &ArtMaintenanceFloodLevel8, &ArtMaintenanceFloodLevel9,
        &ArtMaintenanceFloodLevel10, &ArtMaintenanceFloodLevel11, &ArtMaintenanceFloodLevel12,
        &ArtMaintenanceFloodLevel13, &ArtMaintenanceFloodLevel14,
    };
    unsigned level = z_global(ZORK1_MAINTENANCE_WATER_LEVEL);
    if (level == 0 || level > sizeof(levels) / sizeof(*levels)) return;
    int surface = 89 - 3 * (int)level;
    draw_scene_film_over(levels[level - 1], background, 16);
    draw_pipe_leak(level);
    // The leak is above the water until the room is over half full.
    if (surface > 53 && focused == ZORK1_LEAK) focus_feature_box(ZORK1_LEAK, 184, 49, 9, surface - 47, 2);
}

static void draw_zork1_boat_pov(unsigned room, const Targets *targets, unsigned focused) {
    if (z_parent(chapters[0].player) != ZORK1_MAGIC_BOAT || z_parent(ZORK1_MAGIC_BOAT) != room) return;

    // Use the same tube and slatted floor in every river room.
    // Cargo is drawn afterward so it remains visible on top of the interior.
    draw_masked_pixels(0, 68, ArtBoatInteriorView.width, ArtBoatInteriorView.height,
                       ArtBoatInteriorView.pixels, false);

    // Cargo stands on the slats.
    draw_cargo_aboard(0, ZORK1_MAGIC_BOAT, 0, targets, focused, 120, 104);
    // boat seen from inside: rows 68-90, the bottom of the art band
    if (focused == ZORK1_MAGIC_BOAT) focus_feature_box(ZORK1_MAGIC_BOAT, 0, 68, 240, 23, 3);
}

static void draw_cellar_chute(unsigned focused) {
    // The west alcove contains the foot of the metal ramp from the Slide Room.
    const SceneSprite *art = &ArtCellarChuteRamp;
    draw_room_item(ZORK1_CHUTE, art, item_bounds(art, (ScenePoint){24, 87}), false, focused == ZORK1_CHUTE);
}

static void draw_thief_gear(ScenePoint at, const Targets *targets, unsigned focused) {
    if (z_parent(ZORK1_STILETTO) == ZORK1_THIEF && in_scene(targets, ZORK1_STILETTO))
        draw_contents_sprite(ZORK1_STILETTO, item_pose(0, ZORK1_STILETTO),
                             (ScenePoint){at.x - 12, at.y - 12}, 13, 7, focused == ZORK1_STILETTO);
    if (z_parent(ZORK1_LARGE_BAG) == ZORK1_THIEF && in_scene(targets, ZORK1_LARGE_BAG))
        draw_contents_sprite(ZORK1_LARGE_BAG, item_pose(0, ZORK1_BAG_OF_COINS),
                             (ScenePoint){at.x + 10, at.y - 6}, 13, 13, focused == ZORK1_LARGE_BAG);
    if (z_parent(ZORK1_EGG) == ZORK1_THIEF && in_scene(targets, ZORK1_EGG))
        draw_contents_sprite(ZORK1_EGG, item_pose(0, ZORK1_EGG),
                             (ScenePoint){at.x + 13, at.y - 20}, 8, 9, focused == ZORK1_EGG);
}

// Water running through the open sluice gates, down the dam, and over Aragain Falls.
static void draw_moving_water(const Color *background) {
    enum { STEPS = 8, WATER_SHIFT = 2 };
    static const SceneFilm *const sluices[STEPS] = {
        &ArtDamSluicesFlow0, &ArtDamSluicesFlow1, &ArtDamSluicesFlow2, &ArtDamSluicesFlow3,
        &ArtDamSluicesFlow4, &ArtDamSluicesFlow5, &ArtDamSluicesFlow6, &ArtDamSluicesFlow7,
    };
    static const SceneFilm *const dam_base[STEPS] = {
        &ArtDamBaseWaterFlow0, &ArtDamBaseWaterFlow1, &ArtDamBaseWaterFlow2, &ArtDamBaseWaterFlow3,
        &ArtDamBaseWaterFlow4, &ArtDamBaseWaterFlow5, &ArtDamBaseWaterFlow6, &ArtDamBaseWaterFlow7,
    };
    static const SceneFilm *const falls[STEPS] = {
        &ArtFallsWaterFlow0, &ArtFallsWaterFlow1, &ArtFallsWaterFlow2, &ArtFallsWaterFlow3,
        &ArtFallsWaterFlow4, &ArtFallsWaterFlow5, &ArtFallsWaterFlow6, &ArtFallsWaterFlow7,
    };
    static const SceneFilm *const from_rainbow[STEPS] = {
        &ArtRainbowFallsFlow0, &ArtRainbowFallsFlow1, &ArtRainbowFallsFlow2, &ArtRainbowFallsFlow3,
        &ArtRainbowFallsFlow4, &ArtRainbowFallsFlow5, &ArtRainbowFallsFlow6, &ArtRainbowFallsFlow7,
    };
    static const SceneFilm *const from_canyon[STEPS] = {
        &ArtCanyonFallsFlow0, &ArtCanyonFallsFlow1, &ArtCanyonFallsFlow2, &ArtCanyonFallsFlow3,
        &ArtCanyonFallsFlow4, &ArtCanyonFallsFlow5, &ArtCanyonFallsFlow6, &ArtCanyonFallsFlow7,
    };
    static const SceneFilm *const from_ledge[STEPS] = {
        &ArtLedgeFallsFlow0, &ArtLedgeFallsFlow1, &ArtLedgeFallsFlow2, &ArtLedgeFallsFlow3,
        &ArtLedgeFallsFlow4, &ArtLedgeFallsFlow5, &ArtLedgeFallsFlow6, &ArtLedgeFallsFlow7,
    };
    static const struct { const Color *scene; const SceneFilm *const *water; } moving[] = {
        {art_z1_dam_open, sluices},
        {art_z1_dam_base, dam_base},
        {art_aragain_falls, falls},
        {art_z1_falls_solid, falls},
        {art_z1_rainbow_top, from_rainbow},
        {art_canyon, from_canyon},
        {art_z1_rocky_ledge, from_ledge},
    };
    for (unsigned i = 0; i < sizeof(moving) / sizeof(moving[0]); i++) {
        if (background != moving[i].scene) continue;
        draw_scene_film(moving[i].water[scene_loop_step(WATER_SHIFT) % STEPS], 16);
    }
}

static bool zork1_scenery(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    draw_moving_water(background);
    if (room == ZORK1_CELLAR) draw_cellar_chute(focused);
    if (room == ZORK1_TORCH_ROOM && z_global(ZORK1_DOME_ROPE_TIED)) draw_scene_film(&ArtTorchRoomRopeTied, 16);
    if (room == ZORK1_GRATING_CLEARING || room == ZORK1_GRATING_ROOM) draw_grating(room, targets, focused);
    if (room == ZORK1_SHAFT_ROOM || room == ZORK1_DRAFTY_ROOM) draw_shaft_chain(room);
    if (room == ZORK1_DAM) draw_dam_indicator(focused);
    return false;
}

static FigureView zork1_figure_view(unsigned object, unsigned room, unsigned parent) {
    (void)room;
    (void)parent;
    return object == ZORK1_TROLL && zork1_troll_disappeared() ? FIGURE_HIDDEN : FIGURE_IF_PRESENT;
}

static void zork1_figure_gear(unsigned object, unsigned room, ScenePoint at, const Targets *targets, unsigned focused) {
    (void)room;
    if (object == ZORK1_THIEF) draw_thief_gear(at, targets, focused);
}

static void draw_machine_contents(const Targets *targets, unsigned focused) {
    // The drum behind the open lid. Long items are cut off by its rim.
    if (!z_attr(ZORK1_MACHINE, ATTR_OPEN)) return;
    static const uint8_t half[] = {8, 8, 9, 9, 10, 10, 10, 10, 10, 10, 10, 10, 10, 9, 9, 8, 8, 7, 6, 5};
    enum { DRUM_X = 197, DRUM_TOP = 43 };
    int slot = 0;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned child = targets->id[i];
        const SceneSprite *art = z_parent(child) == ZORK1_MACHINE ? item_pose(0, child) : NULL;
        if (!art) continue;
        int left = DRUM_X - art->width / 2 + (slot & 1 ? 3 : slot ? -3 : 0);
        int top = DRUM_TOP + 18 - (slot >> 1) - art->height;
        if (top < DRUM_TOP) top = DRUM_TOP;
        slot++;
        int low = SCREEN_W, high = 0;
        for (int y = 0; y < art->height; y++) {
            int row = top + y - DRUM_TOP;
            if ((unsigned)row >= sizeof(half)) continue;
            for (int x = 0; x < art->width; x++) {
                Color color = art->pixels[y * art->width + x];
                int from = left + x - DRUM_X;
                if (!(color & 0x8000) || from < -half[row] || from > half[row]) continue;
                if (left + x < low) low = left + x;
                if (left + x > high) high = left + x;
                // Coal is nearly as dark as the drum: catch a little light on it.
                if (child == ZORK1_COAL) color += RGB(16, 16, 16);
                if (!room_art_measuring()) pixel(left + x, top + y, color & 0x7fff);
            }
        }
        if (child == focused && high >= low) {
            report_focused(child, low, top, high - low + 1, art->height);
            corners(child, low - 1, top - 1, high - low + 3, art->height + 2, 3);
        }
    }
}

static void zork1_props(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    if (room == ZORK1_LIVING_ROOM) draw_zork1_trophy_case(targets, focused);
    if (room == ZORK1_MAINTENANCE_ROOM) draw_maintenance_water(background, focused);
    if (room == ZORK1_MACHINE_ROOM) draw_machine_contents(targets, focused);
    draw_zork1_boat_pov(room, targets, focused);
}

static bool zork1_target_anchor(unsigned room, const Targets *targets, unsigned focused) {
    if (room == ZORK1_FALLS && focused == ZORK1_RAINBOW_59 && z_global(ZORK1_RAINBOW_SOLID) &&
        in_scene(targets, focused)) {
        focus_feature_box(focused, 24, 30, 144, 58, 4);
        return true;
    }
    // The story's global basket names the far end of the shaft when the
    // movable basket is in the other room. Focus the visible shaft opening.
    if (focused == ZORK1_BASKET_203 && in_scene(targets, focused)) {
        if (room == ZORK1_SHAFT_ROOM) {
            focus_feature_box(focused, 49, 72, 55, 18, 4);
            return true;
        }
        if (room == ZORK1_DRAFTY_ROOM) {
            focus_feature_box(focused, 98, 15, 42, 22, 4);
            return true;
        }
    }
    // From the bottom of the pit, sand walls rise on every side.
    if (room == ZORK1_SANDY_CAVE && focused == ZORK1_SAND && (int16_t)z_global(ZORK1_DIG_DEPTH) >= 2 &&
        in_scene(targets, focused)) {
        focus_feature_box(focused, 2, 19, 236, 70, 4);
        return true;
    }
    // Drained, the only water left is a stream or pool on the lake bed.
    if (focused == ZORK1_WATER_6 && z_global(ZORK1_RESERVOIR_DRAINED) && in_scene(targets, focused)) {
        switch (room) {
            case ZORK1_RESERVOIR:
            case ZORK1_RESERVOIR_NORTH: focus_feature_box(focused, 93, 29, 45, 18, 4); return true;
            case ZORK1_RESERVOIR_SOUTH: focus_feature_box(focused, 104, 40, 25, 15, 4); return true;
            case ZORK1_DAM: focus_feature_box(focused, 38, 39, 176, 17, 4); return true; // the shrunken pool
            default: break;
        }
    }
    if (room == ZORK1_MACHINE_ROOM && focused == ZORK1_MACHINE && in_scene(targets, focused)) {
        if (z_attr(ZORK1_MACHINE, ATTR_OPEN)) focus_feature_box(focused, 166, 29, 58, 37, 4);
        else focus_feature_box(focused, 183, 29, 41, 37, 4);
        return true;
    }
    if (room == ZORK1_TROLL_ROOM && focused == ZORK1_BLOODY_AXE && z_parent(ZORK1_BLOODY_AXE) == room)
        return true; // The axe's floor sprite has its own focus box in this state.
    if (room == ZORK1_LIVING_ROOM && in_scene(targets, focused)) {
        bool hatch_covered = z_attr(ZORK1_TRAP_DOOR, ZORK1_ATTR_INVISIBLE);
        if (focused == ZORK1_CARPET) {
            // The carpet lies flat or is rolled beside the chair. The shortcut
            // changes the wall behind it, leaving the floor art in place.
            if (hatch_covered) focus_feature_box(ZORK1_CARPET, 53, 68, 148, 23, 4);
            else focus_feature_box(ZORK1_CARPET, 38, 62, 32, 29, 4);
            return true;
        }
        if (focused == ZORK1_TRAP_DOOR) {
            if (!hatch_covered) {
                if (z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN))
                    focus_feature_box(focused, 72, 36, 104, 55, 4);
                else
                    focus_feature_box(focused, 78, 75, 96, 16, 4);
            }
            return true;
        }
    }
    return false;
}

static const SceneSprite *zork1_figure_pose(unsigned object, unsigned room) {
    switch (object) {
        case ZORK1_TROLL:
            if (zork1_villain_unconscious(object)) return &ArtTrollDown;
            if (z_parent(ZORK1_BLOODY_AXE) != object) return &ArtTrollUnarmed;
            break;
        case ZORK1_CYCLOPS:
            if (z_global(ZORK1_CYCLOPS_PASSABLE)) return &ArtCyclopsAsleep;
            break;
        case ZORK1_BAT:
            if (room == ZORK1_BAT_ROOM) return &ArtBatHanging;
            break;
        default: break;
    }
    return NULL;
}

static bool zork1_alternate_item(unsigned object) {
    return object == ZORK1_BOTTLE && z_parent(ZORK1_BOTTLE_WATER) == object;
}

static bool aboard_boat(void) {
    return z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT;
}

static ItemPlace zork1_place_item(unsigned room, unsigned object, const Targets *targets, ItemBounds *reserved) {
    (void)targets;
    // When the player is aboard, the view from inside the boat (drawn after
    // the room items) replaces the shore-side boat sprite.
    if (object == ZORK1_MAGIC_BOAT && aboard_boat()) return PLACE_IN_SCENE;
    // These story props initially sit on scenery but share the room as a parent with dropped items.
    if (object == ZORK1_BAUBLE && !zork1_songbird_visible()) return PLACE_ELSEWHERE;
    if (object == ZORK1_SCARAB && story_touched(0, object)) return PLACE_ELSEWHERE;
    if (room == ZORK1_LIVING_ROOM && story_touched(0, object)) return PLACE_ELSEWHERE;
    if (room == ZORK1_STUDIO && object == ZORK1_OWNERS_MANUAL && story_touched(0, object)) return PLACE_ELSEWHERE;
    if (room == ZORK1_DOME_ROOM && object == ZORK1_ROPE && !z_global(ZORK1_DOME_ROPE_TIED)) return PLACE_ELSEWHERE;
    // In the Clearing's covered state, the leaf pile is part of the
    // background illustration. Keep it selectable without drawing the
    // small inventory sprite over the larger scene art.
    if (room == ZORK1_GRATING_CLEARING && object == ZORK1_PILE_OF_LEAVES &&
        z_parent(object) == room && z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE)) {
        *reserved = (ItemBounds){94, 56, 52, 21};
        return PLACE_IN_SCENE;
    }
    if (object == ZORK1_COFFIN) {
        // Opening the coffin sets TOUCHBIT too. The story clears its pickup score only when taken.
        const uint8_t *value;
        if (z_property(object, ZORK1_TAKE_VALUE, &value) == 2 && !(value[0] || value[1])) return PLACE_ELSEWHERE;
    }
    return PLACE_DRAW;
}

static void zork1_place_pose(unsigned room, unsigned object, const Targets *targets, const SceneSprite **art,
                             ScenePoint *at) {
    (void)art;
    if (room == ZORK1_GRATING_CLEARING && object == ZORK1_PILE_OF_LEAVES && in_scene(targets, ZORK1_GRATING))
        at->x += 48;
}

static bool zork1_draw_placed(unsigned room, unsigned object, const SceneSprite *art, ScenePoint at, bool shadow,
                              unsigned focused, ItemBounds *bounds) {
    bool selected = object == focused;
    if (room == ZORK1_GALLERY && object == ZORK1_PAINTING) {
        // The old large frame is centered above an arch. The story painting
        // belongs on the smaller, lighter wall patch to the right.
        *bounds = (ItemBounds){at.x - 12, at.y - 22, 24, 22};
        draw_scaled_scene_sprite(art, bounds->x, bounds->y, bounds->width, bounds->height);
        if (selected) {
            report_focused(focused, bounds->x, bounds->y, bounds->width, bounds->height);
            corners(focused, bounds->x - 1, bounds->y - 1, bounds->width + 2, bounds->height + 2, 3);
        }
        return true;
    }
    if (room == ZORK1_STUDIO && object == ZORK1_OWNERS_MANUAL) {
        draw_room_item(selected ? focused : object, art, *bounds, shadow, selected);
        pixel(at.x, bounds->y, RGB(92, 74, 57)); // Pin the manual to the wall.
        return true;
    }
    return false;
}

static unsigned zork1_loose_item(unsigned room, unsigned object) {
    (void)room;
    // The boat has no shore-side placement in several river rooms, so it
    // reaches the dropped-item pass while the player is aboard. The interior
    // view already shows the boat around the player.
    if (object == ZORK1_MAGIC_BOAT && aboard_boat()) return LOOSE_HIDDEN;
    return 0;
}

// The hanging bat and the floating ghosts leave the floor free.
static bool zork1_keeps_floor(unsigned object) {
    return object != ZORK1_BAT && object != ZORK1_GHOSTS;
}

static const RoomItem zork1_items[] = {
    ART(ZORK1_JADE_FIGURINE, NewPropsJadeIdol),
    ART(ZORK1_TORCH, TorchFlame),
    ART(ZORK1_LUNCH, LunchFloor),
    ART(ZORK1_MATCHBOOK, MatchbookFolded),
    ART(ZORK1_CRYSTAL_TRIDENT, TridentFloor),
    ART(ZORK1_ANCIENT_MAP, NewPropsMap),
    VARIANT(ZORK1_CANDLES, CandlesOff, CandlesOn, ITEM_WHEN_LIT),
    ART(ZORK1_BLOODY_AXE, AxeFloor),
    ART(ZORK1_OWNERS_MANUAL, BookWhiteClosed),
    ART(ZORK1_ROPE, RopeCoiled),
    ART(ZORK1_COAL, CoalPile),
    ART(ZORK1_PUNCTURED_BOAT, BoatPunctured),
    ART(ZORK1_LEAFLET, LeafletFolded),
    ART(ZORK1_CANARY, NewPropsCanary),
    ART(ZORK1_BRASS_BELL, BellBrass),
    ART(ZORK1_BURNED_OUT_LANTERN, LanternOff),
    ART(ZORK1_PAINTING, NewPropsPainting),
    ART(ZORK1_SKELETON_KEY, RustyKeyIron),
    ART(ZORK1_BAG_OF_COINS, CoinsBag),
    ART(ZORK1_BROWN_SACK, SackTied),
    VARIANT(ZORK1_EGG, EggJewelled, EggBrokenOpen, ITEM_WHEN_OPEN),
    ART(ZORK1_SHAFT_BASKET, BasketHungWicker),
    ART(ZORK1_AIR_PUMP, PumpHandheld),
    ART(ZORK1_SCREWDRIVER, ScrewdriverFloor),
    ART(ZORK1_BROKEN_EGG, EggBrokenOpen),
    ART(ZORK1_LARGE_EMERALD, NewPropsEmerald),
    ART(ZORK1_SCARAB, NewPropsScarab),
    ART(ZORK1_SHOVEL, ShovelFloor),
    ART(ZORK1_BAUBLE, NewPropsBauble),
    ART(ZORK1_BIRDS_NEST, NestWoven),
    ART(ZORK1_VISCOUS_MATERIAL, NewPropsViscous),
    VARIANT(ZORK1_BOTTLE, BottleEmpty, BottleFull, ITEM_WHEN_STORY),
    ART(ZORK1_CRYSTAL_SKULL, SkullCrystal),
    ART(ZORK1_SLAG, NewPropsSlag),
    ART(ZORK1_PILE_OF_BODIES, PileBodiesPile),
    VARIANT(ZORK1_BRASS_LANTERN, LanternOff, LanternOn, ITEM_WHEN_LIT),
    ART(ZORK1_BROKEN_CANARY, NewPropsBrokenCanary),
    ART(ZORK1_POT_OF_GOLD, PotOfGoldFull),
    ART(ZORK1_PILE_OF_LEAVES, LeavesPile),
    ART(ZORK1_BROKEN_LANTERN, BrokenLanternFloor),
    ART(ZORK1_NASTY_KNIFE, KnifeNastyFloor),
    ART(ZORK1_HOT_BELL, BellHotRed),
    VARIANT(ZORK1_COFFIN, CoffinClosed, CoffinOpen, ITEM_WHEN_OPEN),
    ART(ZORK1_TAN_LABEL, BoatLabelTag),
    ART(ZORK1_BROKEN_TIMBER, BrokenTimberFloor),
    ART(ZORK1_RED_BUOY, BuoyRed),
    ART(ZORK1_BOTTLE_WATER, NewPropsWater),
    ART(ZORK1_DIAMOND, NewPropsDiamond),
    ART(ZORK1_PLATINUM_BAR, NewPropsPlatinumBar),
    ART(ZORK1_TUBE, TubeFolded),
    ART(ZORK1_BLACK_BOOK, RitualBookClosed),
    ART(ZORK1_SCEPTRE, SceptreFloor),
    ART(ZORK1_SKELETON, SkeletonSeated),
    ART(ZORK1_MAGIC_BOAT, BoatInflated),
    ART(ZORK1_BOLT, BoltMounted),
    ART(ZORK1_BRACELET, BraceletSapphire),
    ART(ZORK1_TOUR_GUIDEBOOK, BrochureDam),
    ART(ZORK1_GARLIC, NewPropsGarlic),
    ART(ZORK1_PILE_OF_PLASTIC, BoatFolded),
    ART(ZORK1_SWORD, SwordFloor),
    ART(ZORK1_TRUNK_OF_JEWELS, TrunkJewels),
    VARIANT(ZORK1_MAILBOX, MailboxClosed, MailboxOpen, ITEM_WHEN_OPEN),
    ART(ZORK1_RUSTY_KNIFE, KnifeOld),
    ART(ZORK1_WRENCH, WrenchSteel),
    ART(ZORK1_TOOL_CHESTS, ToolChestsCorroded),
    ART(ZORK1_CHALICE, ChaliceSilver),
    ART(ZORK1_STILETTO, NewPropsStiletto),
};

static const ItemPlacement zork1_placements[] = {
    {ZORK1_WEST_OF_HOUSE, ZORK1_MAILBOX, ZORK1_WEST_OF_HOUSE, {57, 80}, true, NULL},
    {ZORK1_WEST_OF_HOUSE, ZORK1_LEAFLET, ZORK1_MAILBOX, {54, 64}, false, &ArtLeafletInside},
    {ZORK1_LIVING_ROOM, ZORK1_ANCIENT_MAP, ZORK1_TROPHY_CASE, {181, 61}, false, NULL},
    {ZORK1_KITCHEN, ZORK1_BOTTLE, ZORK1_KITCHEN_TABLE, {111, 65}, true, NULL},
    {ZORK1_KITCHEN, ZORK1_BROWN_SACK, ZORK1_KITCHEN_TABLE, {140, 67}, true, NULL},
    {ZORK1_UP_A_TREE, ZORK1_BIRDS_NEST, ZORK1_UP_A_TREE, {110, 78}, true, NULL},
    {ZORK1_UP_A_TREE, ZORK1_EGG, ZORK1_BIRDS_NEST, {110, 74}, false, NULL},
    {ZORK1_UP_A_TREE, ZORK1_BROKEN_EGG, ZORK1_BIRDS_NEST, {110, 74}, false, NULL},
    {ZORK1_DOME_ROOM, ZORK1_ROPE, ZORK1_DOME_ROOM, {113, 87}, false, &ArtDomeRopeTied},
    {ZORK1_TORCH_ROOM, ZORK1_TORCH, ZORK1_PEDESTAL, {123, 59}, false, NULL},
    {ZORK1_SANDY_CAVE, ZORK1_SCARAB, ZORK1_SANDY_CAVE, {121, 89}, true, NULL},
    {ZORK1_FOREST_PATH, ZORK1_BAUBLE, ZORK1_FOREST_PATH, {71, 64}, false, NULL},
    {ZORK1_SANDY_BEACH, ZORK1_MAGIC_BOAT, ZORK1_SANDY_BEACH, {145, 85}, true, NULL},
    {ZORK1_SANDY_BEACH, ZORK1_SHOVEL, ZORK1_SANDY_BEACH, {185, 73}, true, NULL},
    {ZORK1_FRIGID_RIVER_37, ZORK1_MAGIC_BOAT, ZORK1_FRIGID_RIVER_37, {153, 86}, false, NULL},
    {ZORK1_HADES_GATE, ZORK1_BRASS_BELL, ZORK1_HADES_GATE, {131, 86}, true, NULL},
    {ZORK1_HADES_GATE, ZORK1_HOT_BELL, ZORK1_HADES_GATE, {131, 86}, true, NULL},
    {ZORK1_HADES_GATE, ZORK1_CANDLES, ZORK1_HADES_GATE, {112, 86}, true, NULL},
    {ZORK1_HADES_GATE, ZORK1_BLACK_BOOK, ZORK1_HADES_GATE, {153, 82}, true, NULL},
    // The shared remains are small and distant through the open Hades gate,
    // then appear in the left corner once the player reaches the Land of the Dead.
    {ZORK1_HADES_GATE, ZORK1_PILE_OF_BODIES, ANY_PARENT, {92, 78}, true, &ArtPileBodiesDistant},
    {ZORK1_LAND_OF_THE_DEAD, ZORK1_PILE_OF_BODIES, ANY_PARENT, {46, 76}, false, NULL},
    {ZORK1_FRIGID_RIVER_45, ZORK1_MAGIC_BOAT, ZORK1_FRIGID_RIVER_45, {123, 86}, false, NULL},
    {ZORK1_GAS_ROOM, ZORK1_BRACELET, ZORK1_GAS_ROOM, {146, 82}, true, NULL},
    {ZORK1_FRIGID_RIVER_53, ZORK1_MAGIC_BOAT, ZORK1_FRIGID_RIVER_53, {125, 86}, false, NULL},
    {ZORK1_LIVING_ROOM, ZORK1_BRASS_LANTERN, ZORK1_LIVING_ROOM, {169, 47}, true, NULL},
    {ZORK1_LIVING_ROOM, ZORK1_SWORD, ZORK1_LIVING_ROOM, {179, 30}, false, NULL},
    {ZORK1_TREASURE_ROOM, ZORK1_CHALICE, ZORK1_TREASURE_ROOM, {116, 83}, true, NULL},
    // Place the painting over the pale portrait-shaped patch on the right side
    // of the Gallery's far wall.
    {ZORK1_GALLERY, ZORK1_PAINTING, ZORK1_GALLERY, {193, 53}, false, NULL},
    {ZORK1_RESERVOIR, ZORK1_TRUNK_OF_JEWELS, ZORK1_RESERVOIR, {131, 82}, true, NULL},
    {ZORK1_RESERVOIR, ZORK1_MAGIC_BOAT, ZORK1_RESERVOIR, {167, 86}, false, NULL},
    {ZORK1_DAM_BASE, ZORK1_MAGIC_BOAT, ZORK1_DAM_BASE, {74, 85}, true, NULL},
    {ZORK1_DAM_BASE, ZORK1_PUNCTURED_BOAT, ZORK1_DAM_BASE, {74, 85}, true, NULL},
    {ZORK1_DAM_BASE, ZORK1_PILE_OF_PLASTIC, ZORK1_DAM_BASE, {72, 83}, true, NULL},
    {ZORK1_DAM_BASE, ZORK1_AIR_PUMP, ZORK1_DAM_BASE, {12, 76}, true, NULL},
    {ZORK1_DAM_LOBBY, ZORK1_TOUR_GUIDEBOOK, ZORK1_DAM_LOBBY, {83, 47}, false, NULL},
    {ZORK1_DAM_LOBBY, ZORK1_MATCHBOOK, ZORK1_DAM_LOBBY, {126, 47}, false, NULL},
    {ZORK1_ALTAR, ZORK1_CANDLES, ZORK1_ALTAR, {93, 70}, false, NULL},
    {ZORK1_ALTAR, ZORK1_BLACK_BOOK, ZORK1_TEMPLE_ALTAR, {135, 70}, false, &ArtRitualBookOpen},
    {ZORK1_DEAD_END_156, ZORK1_COAL, ZORK1_DEAD_END_156, {129, 84}, true, NULL},
    {ZORK1_GRATING_CLEARING, ZORK1_PILE_OF_LEAVES, ZORK1_GRATING_CLEARING, {120, 76}, true, NULL},
    {ZORK1_GRATING_ROOM, ZORK1_PILE_OF_LEAVES, ZORK1_GRATING_ROOM, {120, 84}, true, NULL},
    {ZORK1_WHITE_CLIFFS_SHORE, ZORK1_MAGIC_BOAT, ZORK1_WHITE_CLIFFS_SHORE, {135, 86}, true, NULL},
    {ZORK1_FRIGID_RIVER_174, ZORK1_MAGIC_BOAT, ZORK1_FRIGID_RIVER_174, {132, 87}, false, NULL},
    {ZORK1_FRIGID_RIVER_182, ZORK1_MAGIC_BOAT, ZORK1_FRIGID_RIVER_182, {147, 86}, false, NULL},
    {ZORK1_FRIGID_RIVER_182, ZORK1_RED_BUOY, ZORK1_FRIGID_RIVER_182, {82, 72}, false, NULL},
    {ZORK1_WHITE_CLIFFS_BEACH, ZORK1_MAGIC_BOAT, ZORK1_WHITE_CLIFFS_BEACH, {168, 85}, true, NULL},
    {ZORK1_ATTIC, ZORK1_ROPE, ZORK1_ATTIC, {67, 85}, true, NULL}, // rope lies in the floor corner beside the stairs
    {ZORK1_ATTIC, ZORK1_NASTY_KNIFE, ZORK1_TABLE, {171, 72}, true, NULL}, // knife lies on the attic table
    // The foreground railing continues to the bottom of the room view.
    {ZORK1_ATTIC, ZORK1_STAIRS, ZORK1_LOCAL_GLOBALS, {21, ART_Y + ART_HEIGHT}, false, &ArtAtticRailingRail},
    {ZORK1_RESERVOIR_NORTH, ZORK1_AIR_PUMP, ZORK1_RESERVOIR_NORTH, {176, 84}, true, NULL},
    {ZORK1_MAZE_218, ZORK1_SKELETON, ZORK1_MAZE_218, {96, 77}, true, NULL},
    {ZORK1_MAZE_218, ZORK1_SKELETON_KEY, ZORK1_MAZE_218, {130, 77}, false, NULL},
    {ZORK1_MAZE_218, ZORK1_BAG_OF_COINS, ZORK1_MAZE_218, {143, 82}, true, NULL},
    {ZORK1_MAZE_218, ZORK1_RUSTY_KNIFE, ZORK1_MAZE_218, {74, 83}, false, NULL},
    // The Studio's manual is loosely attached to the wall. Keep it fully on
    // the painted wall panel, clear of the doorway edge so it reads as affixed.
    {ZORK1_STUDIO, ZORK1_OWNERS_MANUAL, ZORK1_STUDIO, {47, 49}, false, &ArtLeafletFolded},
    {ZORK1_MAINTENANCE_ROOM, ZORK1_WRENCH, ZORK1_MAINTENANCE_ROOM, {115, 81}, false, NULL},
    {ZORK1_MAINTENANCE_ROOM, ZORK1_SCREWDRIVER, ZORK1_MAINTENANCE_ROOM, {144, 83}, false, NULL},
    {ZORK1_MAINTENANCE_ROOM, ZORK1_TUBE, ZORK1_MAINTENANCE_ROOM, {163, 79}, false, NULL},
    {ZORK1_MAINTENANCE_ROOM, ZORK1_TOOL_CHESTS, ZORK1_MAINTENANCE_ROOM, {35, 75}, true, NULL},
    {ZORK1_EGYPTIAN_ROOM, ZORK1_COFFIN, ZORK1_EGYPTIAN_ROOM, {120, 78}, true, NULL},
    {ZORK1_SHAFT_ROOM, ZORK1_SHAFT_BASKET, ZORK1_SHAFT_ROOM, {76, 86}, false, NULL},
    {ZORK1_DRAFTY_ROOM, ZORK1_SHAFT_BASKET, ZORK1_DRAFTY_ROOM, {119, 82}, true, NULL},
    {ZORK1_DAM, ZORK1_BOLT, ZORK1_DAM, {120, 79}, false, NULL},
    {ZORK1_ATLANTIS_ROOM, ZORK1_CRYSTAL_TRIDENT, ZORK1_ATLANTIS_ROOM, {57, 88}, true, NULL},
    {ZORK1_RAINBOW_END, ZORK1_POT_OF_GOLD, ZORK1_RAINBOW_END, {86, 84}, true, NULL},
    {ZORK1_TROLL_ROOM, ZORK1_BLOODY_AXE, ZORK1_TROLL_ROOM, {97, 84}, true, NULL},
};

static const ItemShelf zork1_shelves[] = {
    {ZORK1_WEST_OF_HOUSE, ZORK1_MAILBOX, 50, 63, 64, 6, 6, false},
    {ZORK1_KITCHEN, ZORK1_KITCHEN_TABLE, 45, 152, 70, 0, 0, true},
    {ZORK1_ATTIC, ZORK1_TABLE, 113, 205, 71, 0, 0, true},
    {ZORK1_TORCH_ROOM, ZORK1_PEDESTAL, 90, 156, 66, 0, 0, false},
    {ZORK1_ALTAR, ZORK1_TEMPLE_ALTAR, 78, 160, 69, 0, 0, false},
};

static const Encounter zork1_encounters[] = {
    GROUNDED(ZORK1_TROLL, ZORK1_TROLL_ROOM, 124, 82, FACE_LEFT, TROLL, RGB(130, 165, 91), &ArtTrollArmed),
    GROUNDED(ZORK1_THIEF, ZORK1_TREASURE_ROOM, 169, 87, FACE_RIGHT, THIEF, RGB(102, 127, 121), &ArtThiefEncounter),
    HANGING(ZORK1_BAT, ZORK1_BAT_ROOM, 50, 26, FACE_PLAYER, BAT, RGB(127, 102, 125),
            &ArtBatEncounter), // clings to cave ceiling
    // Keep the Cyclops clear of the stair flight at the room's right edge.
    GROUNDED(ZORK1_CYCLOPS, ZORK1_CYCLOPS_ROOM, 145, 85, FACE_PLAYER, CYCLOPS, RGB(172, 126, 85), &ArtCyclopsAwake),
    FLOATING(ZORK1_GHOSTS, ZORK1_HADES_GATE, 120, 83, FACE_PLAYER, 10, false, GHOSTS, RGB(155, 191, 190),
             &ArtGhostsEncounter), // incorporeal
};

static const RoomAnchor zork1_anchors[] = {
    {ZORK1_DOME_ROOM, ZORK1_WOODEN_RAILING, 26, 49, 195, 40},
    {ZORK1_LADDER_TOP, ZORK1_MINE_LADDER, 171, 48, 23, 41},
    {ZORK1_LADDER_TOP, ZORK1_STAIRS, 19, 20, 48, 47},
    {ZORK1_TORCH_ROOM, ZORK1_PEDESTAL, 85, 57, 76, 32},
    {ZORK1_CELLAR, ZORK1_TRAP_DOOR, 90, 17, 61, 11}, // Ceiling hatch, seen from below.
    {ZORK1_GAS_ROOM, ZORK1_STAIRS, 17, 40, 47, 40},
    {ZORK1_MIRROR_NORTH, ZORK1_MIRROR_183, 47, 17, 147, 63},
    {ZORK1_MIRROR_NORTH, ZORK1_MIRROR_234, 47, 17, 147, 63},
    {ZORK1_LADDER_BOTTOM, ZORK1_MINE_LADDER, 164, 17, 24, 65},
    {ZORK1_MACHINE_ROOM, ZORK1_SWITCH, 208, 36, 7, 10},
    {ZORK1_LIVING_ROOM, ZORK1_WOODEN_DOOR, 7, 17, 34, 43},
    {ZORK1_BEHIND_HOUSE, ZORK1_KITCHEN_WINDOW, 80, 15, 53, 61}, // Rear kitchen window frame, open or closed.
    {ZORK1_CHASM, ZORK1_CRACK, 209, 31, 11, 33},
    {ZORK1_MIRROR_SOUTH, ZORK1_MIRROR_234, 47, 17, 147, 63},
    {ZORK1_MIRROR_SOUTH, ZORK1_MIRROR_183, 47, 17, 147, 63},
    {ZORK1_RESERVOIR_SOUTH, ZORK1_WATER_6, 2, 46, 171, 22},
    {ZORK1_ALTAR, ZORK1_TEMPLE_ALTAR, 74, 62, 90, 27},

    // Zork I canyon, waterfall, and rainbow landmarks.
    {ZORK1_CANYON_VIEW, ZORK1_CLIFF, 100, 25, 135, 33},
    {ZORK1_CANYON_VIEW, ZORK1_RIVER, 154, 74, 26, 15},
    {ZORK1_CANYON_VIEW, ZORK1_RAINBOW_59, 74, 60, 43, 20},
    {ZORK1_ROCKY_LEDGE, ZORK1_CLIFF, 2, 17, 125, 72},
    {ZORK1_ROCKY_LEDGE, ZORK1_RIVER, 166, 68, 32, 21},
    {ZORK1_CANYON_BOTTOM, ZORK1_WATER_6, 17, 62, 99, 27},
    {ZORK1_CANYON_BOTTOM, ZORK1_CLIFF, 16, 20, 220, 49},
    {ZORK1_CANYON_BOTTOM, ZORK1_RIVER, 17, 62, 99, 27},
    {ZORK1_RAINBOW_END, ZORK1_WATER_6, 151, 64, 87, 25},
    {ZORK1_RAINBOW_END, ZORK1_RAINBOW_59, 91, 29, 131, 49},
    {ZORK1_RAINBOW_END, ZORK1_RIVER, 151, 64, 87, 25},
    {ZORK1_FALLS, ZORK1_RAINBOW_59, 52, 33, 116, 40},
    {ZORK1_FALLS, ZORK1_RIVER, 112, 63, 51, 26},
    {ZORK1_RAINBOW, ZORK1_RAINBOW_59, 11, 64, 218, 26},
    {ZORK1_DAM_BASE, ZORK1_WATER_6, 108, 61, 128, 26},
    {ZORK1_DAM_BASE, ZORK1_RIVER, 108, 61, 128, 26},
    {ZORK1_FRIGID_RIVER_53, ZORK1_WATER_6, 2, 56, 236, 12},
    {ZORK1_FRIGID_RIVER_53, ZORK1_RIVER, 2, 56, 236, 12},
    {ZORK1_STREAM_VIEW, ZORK1_WATER_6, 2, 47, 192, 36},
    {ZORK1_STREAM, ZORK1_WATER_6, 2, 44, 181, 23},
    {ZORK1_FRIGID_RIVER_37, ZORK1_WATER_6, 64, 59, 172, 8},
    {ZORK1_FRIGID_RIVER_37, ZORK1_RIVER, 64, 59, 172, 8},
    {ZORK1_FRIGID_RIVER_174, ZORK1_WATER_6, 4, 55, 232, 12},
    {ZORK1_FRIGID_RIVER_174, ZORK1_RIVER, 4, 55, 232, 12},
    {ZORK1_FRIGID_RIVER_45, ZORK1_WATER_6, 22, 47, 214, 20},
    {ZORK1_FRIGID_RIVER_45, ZORK1_RIVER, 22, 47, 214, 20},
    {ZORK1_FRIGID_RIVER_182, ZORK1_WATER_6, 26, 45, 210, 22},
    {ZORK1_FRIGID_RIVER_182, ZORK1_RIVER, 26, 45, 210, 22},
    {ZORK1_SANDY_BEACH, ZORK1_WATER_6, 2, 53, 126, 15},
    {ZORK1_SANDY_BEACH, ZORK1_RIVER, 2, 53, 126, 15},
    {ZORK1_SHORE, ZORK1_WATER_6, 99, 48, 139, 41},
    {ZORK1_SHORE, ZORK1_RIVER, 99, 48, 139, 41},
    {ZORK1_FALLS, ZORK1_WATER_6, 112, 63, 51, 26},

    // Zork I house and forest landmarks.
    {ZORK1_WEST_OF_HOUSE, ZORK1_DOOR, 131, 49, 19, 26},
    {ZORK1_WEST_OF_HOUSE, ZORK1_WHITE_HOUSE, 80, 20, 145, 66},
    {ZORK1_WEST_OF_HOUSE, ZORK1_BOARD, 133, 52, 15, 21},
    {ZORK1_WEST_OF_HOUSE, ZORK1_FOREST_1, 2, 17, 75, 68},
    {ZORK1_SOUTH_OF_HOUSE, ZORK1_BOARDED_WINDOW, 28, 18, 44, 52},
    {ZORK1_SOUTH_OF_HOUSE, ZORK1_BOARD, 32, 30, 37, 28},
    {ZORK1_SOUTH_OF_HOUSE, ZORK1_WHITE_HOUSE, 2, 17, 153, 70},
    {ZORK1_SOUTH_OF_HOUSE, ZORK1_FOREST_1, 157, 17, 81, 70},
    {ZORK1_BEHIND_HOUSE, ZORK1_WHITE_HOUSE, 2, 17, 156, 70},
    {ZORK1_BEHIND_HOUSE, ZORK1_FOREST_1, 162, 17, 76, 70},
    {ZORK1_FOREST_32, ZORK1_TREE, 5, 17, 49, 72},
    {ZORK1_FOREST_32, ZORK1_FOREST_1, 59, 17, 178, 69},
    {ZORK1_FOREST_167, ZORK1_TREE, 5, 17, 38, 72},
    {ZORK1_FOREST_167, ZORK1_MOUNTAIN_RANGE, 62, 19, 132, 41},
    {ZORK1_FOREST_221, ZORK1_TREE, 5, 17, 49, 72},
    {ZORK1_FOREST_221, ZORK1_FOREST_1, 59, 17, 178, 69},
    {ZORK1_WHITE_CLIFFS_SHORE, ZORK1_WHITE_CLIFFS, 2, 17, 118, 48},
    {ZORK1_WHITE_CLIFFS_SHORE, ZORK1_WATER_6, 139, 46, 99, 25},
    {ZORK1_WHITE_CLIFFS_SHORE, ZORK1_RIVER, 139, 46, 99, 25},
    {ZORK1_WHITE_CLIFFS_BEACH, ZORK1_WHITE_CLIFFS, 66, 15, 174, 53},
    {ZORK1_WHITE_CLIFFS_BEACH, ZORK1_WATER_6, 2, 59, 100, 27},
    {ZORK1_WHITE_CLIFFS_BEACH, ZORK1_RIVER, 2, 59, 100, 27},
    {ZORK1_DAMP_CAVE, ZORK1_CRACK, 113, 19, 14, 47},
    {ZORK1_DEEP_CANYON, ZORK1_STAIRS, 112, 57, 39, 22},
    {ZORK1_STUDIO, ZORK1_CHIMNEY, 141, 17, 40, 60},
    {ZORK1_NORTH_OF_HOUSE, ZORK1_BOARDED_WINDOW, 186, 31, 44, 48},
    {ZORK1_NORTH_OF_HOUSE, ZORK1_BOARD, 188, 35, 40, 38},
    {ZORK1_NORTH_OF_HOUSE, ZORK1_WHITE_HOUSE, 96, 17, 142, 72},
    {ZORK1_NORTH_OF_HOUSE, ZORK1_FOREST_1, 7, 17, 83, 67},
    {ZORK1_FOREST_PATH, ZORK1_TREE, 97, 17, 141, 70},
    {ZORK1_FOREST_PATH, ZORK1_FOREST_1, 6, 18, 226, 64},
    {ZORK1_UP_A_TREE, ZORK1_TREE, 2, 30, 235, 56},
    {ZORK1_UP_A_TREE, ZORK1_FOREST_1, 7, 17, 226, 65},
    {ZORK1_CLEARING_128, ZORK1_TREE, 11, 17, 39, 65},
    {ZORK1_CLEARING_128, ZORK1_FOREST_1, 54, 17, 182, 68},
    {ZORK1_FOREST_87, ZORK1_TREE, 15, 17, 33, 65},
    {ZORK1_FOREST_87, ZORK1_FOREST_1, 52, 17, 184, 68},
    {ZORK1_KITCHEN, ZORK1_KITCHEN_TABLE, 39, 61, 118, 28},
    {ZORK1_KITCHEN, ZORK1_KITCHEN_WINDOW, 177, 17, 49, 39},
    {ZORK1_KITCHEN, ZORK1_CHIMNEY, 2, 17, 53, 56},
    // Kitchen's two stair treads sit at the far right edge and continue offscreen.
    {ZORK1_KITCHEN, ZORK1_STAIRS, 214, 63, 24, 25},
    {ZORK1_LIVING_ROOM, ZORK1_TROPHY_CASE, 155, 15, 62, 52}, // Cabinet frame and base.
    {ZORK1_LIVING_ROOM, ZORK1_STAIRS, 88, 76, 70, 13}, // Treads below the raised lid.
    {ZORK1_ATTIC, ZORK1_TABLE, 109, 61, 99, 28},
    {ZORK1_CELLAR, ZORK1_STAIRS, 82, 30, 76, 53},
    {ZORK1_CYCLOPS_ROOM, ZORK1_STAIRS, 194, 19, 44, 65},
    {ZORK1_TREASURE_ROOM, ZORK1_STAIRS, 15, 26, 34, 56},
    {ZORK1_SLIDE_ROOM, ZORK1_CHUTE, 55, 22, 86, 67},
    // The troll holds this axe in some states; its floor sprite is framed by
    // the ordinary item renderer once the story drops it into the room.
    {ZORK1_TROLL_ROOM, ZORK1_BLOODY_AXE, 104, 59, 13, 10},
    {ZORK1_MAINTENANCE_ROOM, ZORK1_BLUE_BUTTON, 93, 31, 13, 12},
    {ZORK1_MAINTENANCE_ROOM, ZORK1_YELLOW_BUTTON, 113, 31, 13, 12},
    {ZORK1_MAINTENANCE_ROOM, ZORK1_BROWN_BUTTON, 133, 31, 13, 12},
    {ZORK1_MAINTENANCE_ROOM, ZORK1_RED_BUTTON, 154, 31, 13, 12},
    {ZORK1_DAM, ZORK1_CONTROL_PANEL, 75, 52, 87, 37},
    {ZORK1_DAM, ZORK1_DAM_223, 140, 17, 97, 29},
    {ZORK1_DAM, ZORK1_WATER_6, 2, 39, 224, 20},
    {ZORK1_RESERVOIR, ZORK1_WATER_6, 2, 37, 232, 50},
    {ZORK1_RESERVOIR_NORTH, ZORK1_WATER_6, 2, 37, 232, 50},
    {ZORK1_STONE_BARROW_244, ZORK1_STONE_BARROW_113, 34, 18, 200, 60},
    {ZORK1_STONE_BARROW_244, ZORK1_STONE_DOOR, 168, 22, 42, 54},
    {ZORK1_SANDY_CAVE, ZORK1_SAND, 2, 60, 236, 29},

    // Zork I stairs, engravings, and temple fixtures.
    // The descending stairway is the dark, full-height opening in the left wall.
    {ZORK1_EAST_WEST_PASSAGE, ZORK1_STAIRS, 64, 31, 20, 51},
    {ZORK1_ATLANTIS_ROOM, ZORK1_STAIRS, 174, 17, 64, 72},
    {ZORK1_TORCH_ROOM, ZORK1_STAIRS, 5, 17, 46, 48},
    {ZORK1_TEMPLE, ZORK1_STAIRS, 182, 60, 56, 26},
    {ZORK1_EGYPTIAN_ROOM, ZORK1_STAIRS, 2, 52, 31, 31},
    {ZORK1_CAVE_BELOW_ALTAR, ZORK1_STAIRS, 167, 56, 57, 30},
    {ZORK1_LOUD_ROOM, ZORK1_STAIRS, 168, 32, 57, 45},
    {ZORK1_TINY_CAVE, ZORK1_STAIRS, 167, 56, 57, 30},
    {ZORK1_SMELLY_ROOM, ZORK1_STAIRS, 93, 72, 45, 17},
    {ZORK1_ENGRAVINGS_CAVE, ZORK1_WALL_WITH_ENGRAVINGS, 52, 37, 141, 31},
    {ZORK1_TEMPLE, ZORK1_PRAYER, 185, 17, 52, 39},
};

static const ItemIcon zork1_icons[] = {
    {ZORK1_GARLIC, GARLIC_ICON, RGB(225, 211, 170)},
    {ZORK1_POT_OF_GOLD, GOLD_POT, SCENE_TEAL},
    {ZORK1_BLOODY_AXE, AXE, SCENE_TEAL},
    {ZORK1_CHALICE, CHALICE, SCENE_TEAL},
    {ZORK1_CRYSTAL_TRIDENT, TRIDENT, SCENE_TEAL},
    {ZORK1_MAILBOX, MAILBOX_ICON, RGB(201, 105, 88)},
    {ZORK1_BIRDS_NEST, NEST_ICON, SCENE_TEAL},
    {ZORK1_EGG, EGG_ICON, SCENE_TEAL},
    {ZORK1_BROKEN_EGG, EGG_ICON, SCENE_BROWN},
    {ZORK1_BOTTLE, BOTTLE_ICON, SCENE_TEAL},
    {ZORK1_BROWN_SACK, SACK_ICON, SCENE_TEAL},
    {ZORK1_COFFIN, COFFIN, SCENE_TEAL},
};

const RoomArt zork1_room_art = {
    .anchors = zork1_anchors,
    .anchor_count = sizeof(zork1_anchors) / sizeof(zork1_anchors[0]),
    .encounters = zork1_encounters,
    .encounter_count = sizeof(zork1_encounters) / sizeof(zork1_encounters[0]),
    .items = zork1_items,
    .item_count = sizeof(zork1_items) / sizeof(zork1_items[0]),
    .placements = zork1_placements,
    .placement_count = sizeof(zork1_placements) / sizeof(zork1_placements[0]),
    .shelves = zork1_shelves,
    .shelf_count = sizeof(zork1_shelves) / sizeof(zork1_shelves[0]),
    .icons = zork1_icons,
    .icon_count = sizeof(zork1_icons) / sizeof(zork1_icons[0]),
    .scenery = zork1_scenery,
    .figure_view = zork1_figure_view,
    .figure_gear = zork1_figure_gear,
    .props = zork1_props,
    .target_anchor = zork1_target_anchor,
    .item_contents = draw_zork1_item_contents,
    .figure_pose = zork1_figure_pose,
    .alternate_item = zork1_alternate_item,
    .place_item = zork1_place_item,
    .place_pose = zork1_place_pose,
    .draw_placed = zork1_draw_placed,
    .loose_item = zork1_loose_item,
    .keeps_floor = zork1_keeps_floor,
};
