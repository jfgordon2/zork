#include "rules.h"
#include "ids.h"
#include "../../chapter.h"
#include "../../room_art.h"
#include "../../scene_art.h"
#include "../../scenes.h"
#include "../../ui/theme.h"
#include "oak_lock_art.h"

// Zork II's additions to a room scene: the menhir, the bucket and balloon,
// the stands' spheres, the cage's gas, the finale's glow, and what containers hold.

// The fuse beside the item it belongs to. Its layers were drawn with that item at drawn_at.
static void draw_fuse(ItemBounds item, ScenePoint drawn_at, const SceneFilm *unlit,
                      const SceneFilm *burning_a, const SceneFilm *burning_b) {
    const SceneFilm *film = !zork2_fuse_burning() ? unlit : (room_art_frame() >> 2) & 1 ? burning_b : burning_a;
    if (!film) return;
    SceneFilm fuse = film_beside(film, item.x - drawn_at.x, item.y - drawn_at.y);
    draw_scene_film(&fuse, 16);
}

static void draw_zork2_item_contents(unsigned object, ItemBounds bounds,
                                    const Targets *targets, unsigned focused) {
    if (object == ZORK2_BRICK && z_parent(ZORK2_BLACK_STRING) == ZORK2_BRICK) {
        draw_fuse(bounds, (ScenePoint){166, 72}, &ArtBrickFuseString, &ArtBrickFuseBurningA, &ArtBrickFuseBurningB);
        if (focused == ZORK2_BLACK_STRING) {
            SceneFilm string = film_beside(&ArtBrickFuseString, bounds.x - 166, bounds.y - 72);
            focus_scene_film(ZORK2_BLACK_STRING, &string, 2);
        }
        return;
    }
    if (object == ZORK2_BLACK_STRING) {
        draw_fuse(bounds, (ScenePoint){166, 73}, NULL, &ArtBrickFuseLooseA, &ArtBrickFuseLooseB);
        return;
    }
    if (object == ZORK2_TEAPOT && z_parent(ZORK2_WATER_186) == object && focused == ZORK2_WATER_186)
        focus_feature_box(focused, bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height + 2, 2);
    int center = bounds.x + bounds.width / 2, baseline = bounds.y + bounds.height;
    // The teapot's water is drawn as a focus box over the pot, not a sprite.
    if (object == ZORK2_TEAPOT)
        draw_held_items(1, object, ZORK2_WATER_186, (ScenePoint){center, bounds.y + 4}, 6, 7, 5, targets, focused);
    if (object == ZORK2_PLACE_MAT) {
        bool small = bounds.width < 20; // the mat on the Gazebo table is seen from farther off
        draw_held_items(1, object, 0, (ScenePoint){center, baseline - 1}, small ? 5 : 8, small ? 6 : 10, small ? 5 : 8,
                        targets, focused);
    }
    bool book = object == ZORK2_PURPLE_BOOK || object == ZORK2_GREEN_BOOK || object == ZORK2_BLUE_BOOK ||
                object == ZORK2_WHITE_BOOK;
    if (object != ZORK2_STEEL_BOX && object != ZORK2_WOODEN_CHEST && !book) return;
    unsigned slot = 0, capacity = book ? 1 : 4;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned child = targets->id[i];
        if (z_parent(child) != object) continue;
        const SceneSprite *art = item_pose(1, child);
        if (!art) continue;
        ScenePoint at = {center, baseline - (book ? 3 : 7)};
        if (slot >= capacity) {
            // Show extra cargo in a separate inspection slot so the visible
            // contents keep their places even in an overfilled container.
            if (child != focused) continue;
            at.y -= 14;
        } else if (!book) {
            at.x += (slot & 1) ? 6 : -6;
            at.y -= (slot < 2) ? 5 : 0;
        }
        draw_contents_sprite(child, art, at, book ? 12 : 10, book ? 8 : 5,
                             child == focused);
        slot++;
    }
}

static unsigned stand_socket_height(unsigned object) {
    if (object == ZORK2_OBSIDIAN_STAND) return 10;
    if (object == ZORK2_RUBY_STAND || object == ZORK2_DIAMOND_STAND ||
        object == ZORK2_SAPPHIRE_STAND) return 8;
    return 0;
}

static unsigned draw_stand_spheres(unsigned stand, ScenePoint stand_at, const Targets *targets, unsigned focused,
                                   ItemBounds *occupied, bool *drawn) {
    unsigned socket_height = stand_socket_height(stand);
    if (!socket_height) return 0;

    // Any crystal can be placed here, and so can anything else the story lets
    // the stand hold. A crystal takes the socket first; whatever else is on the
    // stand clusters around its base.
    static const int8_t shifts[] = {0, -14, 14, 28};
    unsigned rendered = 0;
    for (unsigned pass = 0; pass < 2; pass++) {
        for (unsigned i = 0; i < targets->count; i++) {
            unsigned object = targets->id[i];
            bool sphere = object == ZORK2_RUBY_SPHERE || object == ZORK2_DIAMOND_SPHERE ||
                          object == ZORK2_SAPPHIRE_SPHERE || object == ZORK2_OBSIDIAN_SPHERE;
            if (sphere != (pass == 0) || z_parent(object) != stand) continue;
            const SceneSprite *art = item_pose(1, object);
            if (!art) continue;
            ScenePoint at = {stand_at.x + shifts[rendered < 4 ? rendered : 3], stand_at.y};
            if (!rendered) at.y -= socket_height;
            ItemBounds bounds = item_bounds(art, at);
            draw_room_item(object, art, bounds, rendered != 0, object == focused);
            occupied[rendered++] = bounds;
            drawn[object] = true;
        }
    }
    return rendered;
}

static void draw_menhir(unsigned focused) {
    // MENHIR-POSITION in the bundled Zork II story tracks movement and levitation.
    unsigned position = z_global(ZORK2_MENHIR_POSITION);
    if (position == 2 || z_parent(ZORK2_MENHIR_166) == ZORK2_PENTAGRAM_ROOM) return;
    const SceneSprite *art = position == 1 ? &ArtMenhirFallen : &ArtMenhirUpright;
    ScenePoint at = position == 1 ? (ScenePoint){100, 83} : (ScenePoint){40, position == 3 ? 64 : 79};
    ItemBounds bounds = item_bounds(art, at);
    // In Release 63, waving the wand at the upright menhir sets G63 to -1
    // until the follow-up "float" command. That is the short-lived dim-glow state.
    bool enchanted = position == 0 && z_global(ZORK2_MENHIR_ENCHANTED) == 0xffff;
    bool selected = focused == ZORK2_MENHIR_84 || focused == ZORK2_MENHIR_166;
    if (position == 3) {
        // Afloat, it rises and sinks a little. Its shadow stays on the floor it
        // left, and its focus box covers the whole of its travel.
        enum { STEPS = 8, FLOAT_SHIFT = 4, TRAVEL = 2 };
        static const uint8_t lift[STEPS] = {0, 0, 1, TRAVEL, TRAVEL, TRAVEL, 1, 0};
        ground_shadow(30, 78, 20);
        ItemBounds afloat = bounds;
        afloat.y -= lift[scene_loop_step(FLOAT_SHIFT) % STEPS];
        draw_room_item(focused, art, afloat, false, false);
        if (selected) {
            bounds.y -= TRAVEL;
            bounds.height += TRAVEL;
            report_focused(focused, bounds.x, bounds.y, bounds.width, bounds.height);
            corners(focused, bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height + 2, 3);
        }
        return;
    }
    draw_room_item(focused, art, bounds, true, selected && !enchanted);
    if (enchanted) {
        // The glow spreads past the stone, so its focus box goes on last.
        draw_scene_film(&ArtMenhirGlowEnchanted, 16);
        if (selected) {
            report_focused(focused, bounds.x, bounds.y, bounds.width, bounds.height);
            corners(focused, bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height + 2, 3);
        }
    }
}

static void draw_vehicle_contents(unsigned parent, const Targets *targets, unsigned focused,
                                  ScenePoint first, int spacing, unsigned capacity,
                                  unsigned width, unsigned height) {
    unsigned slot = 0;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned child = targets->id[i];
        if (child == ZORK2_PLAYER || (parent == ZORK2_BUCKET && child == ZORK2_WATER_186) || z_parent(child) != parent)
            continue;
        const SceneSprite *art = item_pose(1, child);
        if (!art) continue;
        if (slot >= capacity && child != focused) continue;
        unsigned visible_slot = slot < capacity ? slot : capacity;
        draw_contents_sprite(child, art, (ScenePoint){first.x + (int)visible_slot * spacing, first.y},
                             width, height, focused == child);
        slot++;
    }
}

static void draw_zork2_bucket(unsigned room, const Targets *targets, unsigned focused) {
    if ((room != ZORK2_CIRCULAR_ROOM && room != ZORK2_TOP_OF_WELL) || !in_scene(targets, ZORK2_BUCKET) ||
        z_parent(ZORK2_BUCKET) != room)
        return;
    if (z_parent(ZORK2_PLAYER) == ZORK2_BUCKET) {
        const SceneSprite *rim = &ArtBucketPovRim;
        draw_room_item(ZORK2_BUCKET, rim, item_bounds(rim, (ScenePoint){120, 90}), false, focused == ZORK2_BUCKET);
        draw_cargo_aboard(1, ZORK2_BUCKET, ZORK2_WATER_186, targets, focused, 120, 140);
        if (z_parent(ZORK2_WATER_186) == ZORK2_BUCKET) {
            draw_scene_film(&ArtBucketWaterPov, 16);
            if (focused == ZORK2_WATER_186) focus_scene_film(ZORK2_WATER_186, &ArtBucketWaterPov, 2);
        }
        return;
    }
    // The bucket hangs by its bail, which the well's rope is tied to.
    const SceneSprite *art = &ArtBucketHungWooden;
    ScenePoint at = room == ZORK2_TOP_OF_WELL ? (ScenePoint){82, 82} : (ScenePoint){141, 86};
    ItemBounds bounds = item_bounds(art, at);
    draw_scene_film(room == ZORK2_TOP_OF_WELL ? &ArtWellRopeTop : &ArtWellRopeBottom, 16);
    draw_room_item(ZORK2_BUCKET, art, bounds, room == ZORK2_CIRCULAR_ROOM, focused == ZORK2_BUCKET);
    if (z_parent(ZORK2_WATER_186) == ZORK2_BUCKET) {
        // The story specifies a puddle, not a bucket filled to its rim.
        SceneFilm puddle = film_beside(&ArtBucketWaterHung, at.x - 82, at.y - 82);
        draw_scene_film(&puddle, 16);
        if (focused == ZORK2_WATER_186) focus_scene_film(ZORK2_WATER_186, &puddle, 2);
    }
    draw_vehicle_contents(52, targets, focused, (ScenePoint){at.x - 6, bounds.y + 16}, 6, 3, 5, 5);
}

// The hook painted on each ledge's wall. The Narrow Ledge's sits a little
// higher once the way out through the wall is open.
static void focus_ledge_hook(unsigned object, unsigned room, bool escape) {
    if (room == ZORK2_WIDE_LEDGE) focus_feature_box(object, 58, 34, 13, 15, 2);
    else if (escape) focus_feature_box(object, 78, 27, 12, 16, 2);
    else focus_feature_box(object, 84, 31, 12, 16, 2);
}

static void draw_zork2_balloon(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    if (z_parent(ZORK2_BALLOON) != room || !in_scene(targets, ZORK2_BALLOON)) return;
    bool aboard = z_parent(ZORK2_PLAYER) == ZORK2_BALLOON;
    bool inflated = z_global(ZORK2_BALLOON_INFLATED);
    const SceneSprite *art = aboard ? &ArtBalloonBasketPov :
                            inflated ? &ArtBalloonInflatedVehicle : &ArtBalloonDeflatedVehicle;
    ScenePoint at = aboard ? (ScenePoint){120, 90} :
                    (room == ZORK2_NARROW_LEDGE ||
                        room == ZORK2_WIDE_LEDGE) ? (ScenePoint){109, 89} : (ScenePoint){165, 89};
    ItemBounds bounds = item_bounds(art, at);
    draw_room_item(ZORK2_BALLOON, art, bounds, !aboard, aboard && focused == ZORK2_BALLOON);
    if (aboard && inflated) {
        const SceneSprite *envelope = &ArtBalloonEnvelopeOpenMouth;
        ItemBounds canopy = item_bounds(envelope, (ScenePoint){120, 22});
        int clipped_rows = 15 - canopy.y;
        // Only the far pair of ropes is in view; the near pair is behind the player.
        draw_scene_film(&ArtBalloonShroudsPov, 16);
        draw_masked_pixels(canopy.x, 15, canopy.width, canopy.height - clipped_rows,
                           envelope->pixels + clipped_rows * canopy.width, false);
        if (focused == ZORK2_CLOTH_BAG)
            focus_feature_box(ZORK2_CLOTH_BAG, canopy.x - 1, 15, canopy.width + 2,
                              canopy.height - clipped_rows + 1, 3);
    } else if (aboard) {
        const SceneSprite *bag = &ArtBalloonClothBagDeflated;
        draw_room_item(ZORK2_CLOTH_BAG, bag, item_bounds(bag, (ScenePoint){64, 89}), false, focused == ZORK2_CLOTH_BAG);
    } else if (focused == ZORK2_BALLOON || focused == ZORK2_CLOTH_BAG) {
        if (inflated && focused == ZORK2_CLOTH_BAG)
            focus_feature_box(ZORK2_CLOTH_BAG, bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height - 19, 3);
        else if (inflated)
            focus_feature_box(ZORK2_BALLOON, at.x - 13, 70, 26, 21, 3);
        else if (focused == ZORK2_CLOTH_BAG)
            focus_feature_box(ZORK2_CLOTH_BAG, at.x - 10, 51, 39, 39, 3);
        else
            focus_feature_box(ZORK2_BALLOON, bounds.x - 1, bounds.y - 1, 26, bounds.height + 2, 3);
    }
    if (aboard) {
        // Leave room for the burner, and for the bag while it lies in the basket.
        draw_cargo_aboard(1, ZORK2_BALLOON, 0, targets, focused, inflated ? 106 : 122, inflated ? 104 : 74);
    } else draw_vehicle_contents(169, targets, focused, (ScenePoint){at.x - 6, 82}, 5, 3, 4, 4);
    // Outside, the deflated basket art stands further left and higher than the inflated one.
    int burner_x = aboard ? 173 : inflated ? at.x : at.x - 13;
    int burner_y = aboard ? 78 : inflated ? 81 : 71;
    if (z_parent(ZORK2_NEWSPAPER) == ZORK2_RECEPTACLE && in_scene(targets, ZORK2_NEWSPAPER)) {
        const SceneSprite *paper = &ArtBalloonNewspaperKindling;
        draw_contents_sprite(ZORK2_NEWSPAPER, paper, (ScenePoint){burner_x, burner_y},
                             aboard ? 15 : 8, aboard ? 18 : 9, focused == ZORK2_NEWSPAPER);
        if (z_attr(ZORK2_NEWSPAPER, ATTR_LIT)) {
            enum { STEPS = 4, FLAME_SHIFT = 3 };
            static const SceneFilm *const near[STEPS] = {
                &ArtBalloonFlamePov, &ArtBalloonFlamePov1, &ArtBalloonFlamePov2, &ArtBalloonFlamePov3,
            };
            static const SceneFilm *const far[STEPS] = {
                &ArtBalloonFlameVehicle, &ArtBalloonFlameVehicle1, &ArtBalloonFlameVehicle2, &ArtBalloonFlameVehicle3,
            };
            unsigned step = scene_loop_step(FLAME_SHIFT) % STEPS;
            SceneFilm flame = aboard ? *near[step] : film_beside(far[step], burner_x - 109, burner_y - 81);
            draw_scene_film(&flame, 16);
        }
    }
    if (in_scene(targets, ZORK2_BRAIDED_WIRE)) {
        bool moored = (room == ZORK2_NARROW_LEDGE || room == ZORK2_WIDE_LEDGE) && z_global(ZORK2_BALLOON_TIED);
        if (moored) {
            const SceneFilm *wire =
                room == ZORK2_WIDE_LEDGE ? (aboard ? &ArtMooringWireWidePov : &ArtMooringWireWideLedge) :
                background == art_z2_narrow_ledge_escape ?
                    (aboard ? &ArtMooringWireEscapePov : &ArtMooringWireEscapeLedge) :
                    (aboard ? &ArtMooringWireNarrowPov : &ArtMooringWireNarrowLedge);
            draw_scene_film(wire, 16);
            if (focused == ZORK2_BRAIDED_WIRE) focus_scene_film(ZORK2_BRAIDED_WIRE, wire, 2);
        } else {
            SceneFilm wire = aboard ? ArtLooseWirePov :
                             film_beside(inflated ? &ArtLooseWireLedge : &ArtLooseWireDeflated, at.x - 109, 0);
            draw_scene_film(&wire, 16);
            if (focused == ZORK2_BRAIDED_WIRE) focus_scene_film(ZORK2_BRAIDED_WIRE, &wire, 2);
        }
    }
    if (focused == ZORK2_RECEPTACLE) {
        if (aboard) focus_feature_box(ZORK2_RECEPTACLE, 165, 76, 17, 15, 2);
        else if (inflated) focus_feature_box(ZORK2_RECEPTACLE, at.x - 5, 69, 12, 13, 2);
        else focus_feature_box(ZORK2_RECEPTACLE, at.x - 18, 61, 11, 12, 2);
    }
}

static void draw_zork2_cage(void) {
    static const SceneFilm *const gas[] = {
        &ArtSteelCageGas0, &ArtSteelCageGas1, &ArtSteelCageGas2, &ArtSteelCageGas3,
        &ArtSteelCageGas4, &ArtSteelCageGas5, &ArtSteelCageGas6, &ArtSteelCageGas7,
    };
    // The room is reached only after the cage drops. The transcript says the
    // gas starts immediately, so it drifts low behind the bars on every visit.
    draw_scene_film(&ArtSteelCageBars, 16);
    draw_scene_film(gas[(room_art_frame() >> 3) & 7], 16);
}

// Both views use the same shield plate and hinged cover. The frame and leaf
// are assembled from shared artwork in tools/build_oak_door.py.
static void draw_z2_oak_door_hardware(unsigned room, const Targets *targets, unsigned focused) {
    bool tiny = room == ZORK2_TINY_ROOM;
    bool open = z_attr(ZORK2_OAK_DOOR, ATTR_OPEN);
    unsigned lid = tiny ? ZORK2_METAL_LID_112 : ZORK2_METAL_LID_109;
    unsigned keyhole = tiny ? ZORK2_KEYHOLE_130 : ZORK2_KEYHOLE_108;
    int x = tiny ? 135 : 100, y = 51;
    bool lid_open = z_attr(lid, ATTR_OPEN);
    draw_masked_pixels(x, y, oak_plate.width, oak_plate.height, oak_plate.pixels, !tiny);
    const SceneSprite *cover = lid_open ? &oak_lid_up : &oak_lid;
    draw_masked_pixels(x, lid_open ? y - 8 : y, cover->width, cover->height, cover->pixels, !tiny);
    // A key in this side's lock stands out from it, in front of its plate.
    if (in_scene(targets, ZORK2_RUSTY_IRON_KEY) && z_parent(ZORK2_RUSTY_IRON_KEY) == keyhole) {
        const SceneSprite *key = &ArtRustyKeyInserted;
        draw_room_item(ZORK2_RUSTY_IRON_KEY, key, item_bounds(key, (ScenePoint){x + 2, 66}), false,
                       focused == ZORK2_RUSTY_IRON_KEY);
    }
    if (focused == ZORK2_OAK_DOOR) {
        if (tiny) focus_feature_box(focused, open ? 163 : 141, 23, open ? 15 : 37, 62, 3);
        else focus_feature_box(focused, open ? 38 : 63, open ? 16 : 23, open ? 25 : 36, open ? 75 : 62, 3);
    }
    if (focused == ZORK2_BARRED_WINDOW) {
        if (tiny) focus_feature_box(focused, open ? 167 : 152, open ? 36 : 34, open ? 6 : 15, 12, 2);
        else focus_feature_box(focused, open ? 44 : 73, open ? 31 : 34, open ? 10 : 15, 12, 2);
    }
    if (focused == keyhole || focused == lid)
        focus_feature_box(focused, x, focused == lid && lid_open ? y - 8 : y, 5, 9, 2);
}

// The open door stands edge on in the Guarded Room and swings into view in the
// Workshop, with the lizard's head still nailed to its face.
static void draw_z2_open_door_lizard(void) {
    if (!z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN) || z_parent(ZORK2_LIZARD) != ZORK2_GUARDED_ROOM) return;
    draw_scene_film(z_global(ZORK2_LIZARD_ASLEEP) ? &ArtLizardDoorWorkshopAsleep : &ArtLizardDoorWorkshopAwake, 16);
}

static void draw_zork2_cues(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    draw_zork2_bucket(room, targets, focused);
    draw_zork2_balloon(room, background, targets, focused);
    if ((focused == ZORK2_HOOK_88 || focused == ZORK2_HOOK_65) && in_scene(targets, focused))
        focus_ledge_hook(focused, room, background == art_z2_narrow_ledge_escape);
    if (room == ZORK2_WORKSHOP) draw_z2_open_door_lizard();
    if (focused == ZORK2_COBWEB_DOOR && room == ZORK2_WORKSHOP)
        focus_feature_box(ZORK2_COBWEB_DOOR, 187, 15, z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN) ? 53 : 40,
                          z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN) ? 65 : 55, 3);
    if (focused == ZORK2_COBWEB_DOOR && room == ZORK2_GUARDED_ROOM)
        focus_feature_box(ZORK2_COBWEB_DOOR, 141, 15, 53, 60, 3);
    if (room == ZORK2_DUSTY_ROOM && z_parent(ZORK2_BRICK) == ZORK2_HOLE) {
        // The charge occupies the chipped oblong hole in the safe's front door.
        draw_scaled_scene_sprite(item_pose(1, ZORK2_BRICK), 176, 46, 11, 5);
        if (focused == ZORK2_BRICK) {
            report_focused(focused, 176, 46, 11, 5);
            corners(focused, 175, 45, 13, 7, 2);
        }
        if (z_parent(ZORK2_BLACK_STRING) == ZORK2_BRICK) {
            draw_scene_film(&ArtBoxFuseString, 16);
            if (zork2_fuse_burning())
                draw_scene_film((room_art_frame() >> 2) & 1 ? &ArtBoxFuseSparkB : &ArtBoxFuseSparkA, 16);
            if (focused == ZORK2_BLACK_STRING) focus_scene_film(ZORK2_BLACK_STRING, &ArtBoxFuseString, 2);
        }
    }
    if (room == ZORK2_CERBERUS_ROOM && z_parent(ZORK2_DOG_COLLAR) == ZORK2_CERBERUS) {
        const SceneSprite *collar = &ArtCollarWorn;
        // Only the front/lower arc is in front of the Cerberus from this view;
        // the upper half wraps behind the neck and is hidden by the body.
        int width = collar->width, height = collar->height;
        int x = 145 - width / 2, y = 65 - height;
        int front = height / 2;
        draw_masked_pixels(x, y + front, width, height - front,
                           collar->pixels + front * width, false);
        if (focused == ZORK2_DOG_COLLAR) focus_feature_box(ZORK2_DOG_COLLAR, x, y, width, height, 3);
    }
    if (room == ZORK2_TINY_ROOM || room == ZORK2_DREARY_ROOM) draw_z2_oak_door_hardware(room, targets, focused);
    if (room == ZORK2_ODDLY_ANGLED_ROOM_202 || room == ZORK2_ODDLY_ANGLED_ROOM_121 ||
        room == ZORK2_ODDLY_ANGLED_ROOM_242 || room == ZORK2_ODDLY_ANGLED_ROOM_75 ||
        room == ZORK2_ODDLY_ANGLED_ROOM_95 || room == ZORK2_ODDLY_ANGLED_ROOM_142 ||
            room == ZORK2_ODDLY_ANGLED_ROOM_185 || room == ZORK2_ODDLY_ANGLED_ROOM_226 ||
            room == ZORK2_ANGLED_ENTRY) {
        // Story text: global 58 = 0..4 reads dark, flickering dimly, dimly glowing, glowing,
        // glowing brightly; global 13 (passage opened) reads "glowing serenely".
        static const unsigned glass_light[] = {18, 30, 44, 62, 83, 100};
        unsigned glow = z_global(ZORK2_DIAMOND_GLOW);
        if (glow > 4) glow = 4;
        if (z_global(ZORK2_DIAMOND_SOLVED)) glow = 5;
        const SceneSprite *window = &ArtDiamondFloorWindowPane;
        int left = 120 - window->width / 2, top = 76 - window->height / 2;
        for (int y = 0; y < window->height; y++) {
            for (int x = 0; x < window->width; x++) {
                Color color = window->pixels[y * window->width + x];
                if (!(color & 0x8000)) continue;
                unsigned red = color & 31, green = (color >> 5) & 31, blue = (color >> 10) & 31;
                if (green > red && green > blue) {
                    unsigned light = glass_light[glow];
                    color = RGB(red * 8 * light / 100, green * 8 * light / 100,
                                blue * 8 * light / 100);
                }
                pixel(left + x, top + y, color & 0x7fff);
            }
        }
        if (focused == ZORK2_DIAMOND_SHAPED_WINDOW)
            focus_feature_box(ZORK2_DIAMOND_SHAPED_WINDOW, left - 2, top - 2, window->width + 4, window->height + 4, 2);
    }
    if (room == ZORK2_GAS_CAGE) draw_zork2_cage();
    unsigned finale_stage = room_art_finale_stage(), finale_age = room_art_finale_age();
    if (room == ZORK2_LANDING && (finale_stage == 0 || (finale_stage == 1 && finale_age < 64))) {
        // Follow the displayed narration: undulating lines, their flare, then disappearance.
        static const SceneFilm *const waves[] = {
            &ArtPowerLinesPhase0, &ArtPowerLinesPhase1, &ArtPowerLinesPhase2, &ArtPowerLinesPhase3,
            &ArtPowerLinesPhase4, &ArtPowerLinesPhase5, &ArtPowerLinesPhase6, &ArtPowerLinesPhase7,
            &ArtPowerLinesPhase8, &ArtPowerLinesPhase9, &ArtPowerLinesPhase10, &ArtPowerLinesPhase11,
        };
        if (finale_stage == 1) draw_scene_film(&ArtPowerLinesFlare, 16 - finale_age / 4);
        else draw_scene_film(waves[(room_art_frame() >> 3) % 12], 16);
    }
}

// The depository's curtain of light, the leak in the Pool Room, the glow
// through the crack in the Dreary Room, and the steam where the ice melted.
static void draw_moving_light(const Color *background) {
    enum { STEPS = 8, LEAK_SHIFT = 2, CURTAIN_SHIFT = 3, CRACK_SHIFT = 4, STEAM_SHIFT = 4 };
    static const SceneFilm *const curtain[] = {
        &ArtBankCurtainGlow0, &ArtBankCurtainGlow1, &ArtBankCurtainGlow2, &ArtBankCurtainGlow3,
        &ArtBankCurtainGlow4, &ArtBankCurtainGlow5, &ArtBankCurtainGlow6, &ArtBankCurtainGlow7,
    };
    static const SceneFilm *const pool[] = {
        &ArtPoolLeakGlow0, &ArtPoolLeakGlow1, &ArtPoolLeakGlow2, &ArtPoolLeakGlow3,
        &ArtPoolLeakGlow4, &ArtPoolLeakGlow5, &ArtPoolLeakGlow6, &ArtPoolLeakGlow7,
    };
    static const SceneFilm *const dry_pool[] = {
        &ArtDryPoolLeakGlow0, &ArtDryPoolLeakGlow1, &ArtDryPoolLeakGlow2, &ArtDryPoolLeakGlow3,
        &ArtDryPoolLeakGlow4, &ArtDryPoolLeakGlow5, &ArtDryPoolLeakGlow6, &ArtDryPoolLeakGlow7,
    };
    static const SceneFilm *const steam[] = {
        &ArtIceSteamGlow0, &ArtIceSteamGlow1, &ArtIceSteamGlow2, &ArtIceSteamGlow3,
        &ArtIceSteamGlow4, &ArtIceSteamGlow5, &ArtIceSteamGlow6, &ArtIceSteamGlow7,
    };
    static const SceneFilm *const crack[] = {
        &ArtDrearyCrackGlow0, &ArtDrearyCrackGlow1, &ArtDrearyCrackGlow2, &ArtDrearyCrackGlow3,
        &ArtDrearyCrackGlow4,
    };
    static const SceneFilm *const open_crack[] = {
        &ArtDrearyOpenCrackGlow0, &ArtDrearyOpenCrackGlow1, &ArtDrearyOpenCrackGlow2, &ArtDrearyOpenCrackGlow3,
        &ArtDrearyOpenCrackGlow4,
    };
    // The crack brightens and then dims.
    static const uint8_t brightness[STEPS] = {2, 3, 4, 3, 2, 1, 0, 1};
    if (background == art_bank_depository) draw_scene_film(curtain[scene_loop_step(CURTAIN_SHIFT) % STEPS], 16);
    if (background == art_z2_pool) draw_scene_film(pool[scene_loop_step(LEAK_SHIFT) % STEPS], 16);
    if (background == art_z2_pool_dry) draw_scene_film(dry_pool[scene_loop_step(LEAK_SHIFT) % STEPS], 16);
    if (background == art_z2_ice_melted) draw_scene_film(steam[scene_loop_step(STEAM_SHIFT) % STEPS], 16);
    if (background == art_z2_dreary_room || background == art_z2_dreary_open) {
        unsigned glow = brightness[scene_loop_step(CRACK_SHIFT) % STEPS];
        draw_scene_film(background == art_z2_dreary_room ? crack[glow] : open_crack[glow], 16);
    }
}

// The mist that comes from the Cool Room's west tunnel.
static void draw_cool_mist(void) {
    enum { STEPS = 8, MIST_SHIFT = 4 };
    static const SceneFilm *const tunnel[STEPS] = {
        &ArtCoolMistTunnel0, &ArtCoolMistTunnel1, &ArtCoolMistTunnel2, &ArtCoolMistTunnel3,
        &ArtCoolMistTunnel4, &ArtCoolMistTunnel5, &ArtCoolMistTunnel6, &ArtCoolMistTunnel7,
    };
    static const SceneFilm *const left[STEPS] = {
        &ArtCoolMistLeft0, &ArtCoolMistLeft1, &ArtCoolMistLeft2, &ArtCoolMistLeft3,
        &ArtCoolMistLeft4, &ArtCoolMistLeft5, &ArtCoolMistLeft6, &ArtCoolMistLeft7,
    };
    static const SceneFilm *const right[STEPS] = {
        &ArtCoolMistRight0, &ArtCoolMistRight1, &ArtCoolMistRight2, &ArtCoolMistRight3,
        &ArtCoolMistRight4, &ArtCoolMistRight5, &ArtCoolMistRight6, &ArtCoolMistRight7,
    };
    unsigned step = scene_loop_step(MIST_SHIFT) % STEPS;
    draw_scene_film(tunnel[step], 16);
    draw_scene_film(left[step], 16);
    draw_scene_film(right[step], 16);
}

// The moss that lights the great cavern and the garden.
static void draw_cavern_moss(const Color *background) {
    static const struct { const Color *scene; const SceneFilm *moss; } rooms[] = {
        {art_great_cavern, &ArtRoomGlowCavern},
        {art_z2_narrow_tunnel, &ArtRoomGlowTunnel},
        {art_z2_topiary, &ArtRoomGlowTopiary},
        {art_z2_topiary_moved, &ArtRoomGlowTopiaryMoved},
        {art_z2_topiary_closing, &ArtRoomGlowTopiaryClosing},
        {art_z2_formal_garden, &ArtRoomGlowGarden},
        {art_z2_garden_north, &ArtRoomGlowGardenNorth},
    };
    for (unsigned i = 0; i < sizeof(rooms) / sizeof(rooms[0]); i++)
        if (background == rooms[i].scene) draw_moss_glow(rooms[i].moss);
}

// The spin field. The Machine Room's square and round buttons set how fast it
// turns, and its triangular button sends it between the Carousel Room and the
// Low Room. Light turns around the floor of the room it is in. While it turns
// the Carousel Room, the Low Room's carved gear turns with it. The Machine
// Room's left tube glows while it is in the Carousel Room, the right one while
// it is in the Low Room. Everything turns or flickers faster when it does.
static void draw_spin_field(unsigned room) {
    enum { STEPS = 8, SLOW_SHIFT = 3, FAST_SHIFT = 1, FLICKERS = 4, SLOW_FLICKER = 4, FAST_FLICKER = 2 };
    static const SceneFilm *const carousel[3][STEPS] = {
        {&ArtCarouselFieldLeft0, &ArtCarouselFieldLeft1, &ArtCarouselFieldLeft2, &ArtCarouselFieldLeft3,
         &ArtCarouselFieldLeft4, &ArtCarouselFieldLeft5, &ArtCarouselFieldLeft6, &ArtCarouselFieldLeft7},
        {&ArtCarouselFieldMiddle0, &ArtCarouselFieldMiddle1, &ArtCarouselFieldMiddle2, &ArtCarouselFieldMiddle3,
         &ArtCarouselFieldMiddle4, &ArtCarouselFieldMiddle5, &ArtCarouselFieldMiddle6, &ArtCarouselFieldMiddle7},
        {&ArtCarouselFieldRight0, &ArtCarouselFieldRight1, &ArtCarouselFieldRight2, &ArtCarouselFieldRight3,
         &ArtCarouselFieldRight4, &ArtCarouselFieldRight5, &ArtCarouselFieldRight6, &ArtCarouselFieldRight7},
    };
    static const SceneFilm *const low_room_floor[3][STEPS] = {
        {&ArtLowRoomFloorLeft0, &ArtLowRoomFloorLeft1, &ArtLowRoomFloorLeft2, &ArtLowRoomFloorLeft3,
         &ArtLowRoomFloorLeft4, &ArtLowRoomFloorLeft5, &ArtLowRoomFloorLeft6, &ArtLowRoomFloorLeft7},
        {&ArtLowRoomFloorMiddle0, &ArtLowRoomFloorMiddle1, &ArtLowRoomFloorMiddle2, &ArtLowRoomFloorMiddle3,
         &ArtLowRoomFloorMiddle4, &ArtLowRoomFloorMiddle5, &ArtLowRoomFloorMiddle6, &ArtLowRoomFloorMiddle7},
        {&ArtLowRoomFloorRight0, &ArtLowRoomFloorRight1, &ArtLowRoomFloorRight2, &ArtLowRoomFloorRight3,
         &ArtLowRoomFloorRight4, &ArtLowRoomFloorRight5, &ArtLowRoomFloorRight6, &ArtLowRoomFloorRight7},
    };
    static const SceneFilm *const gear[STEPS] = {
        &ArtLowRoomGearGlow0, &ArtLowRoomGearGlow1, &ArtLowRoomGearGlow2, &ArtLowRoomGearGlow3,
        &ArtLowRoomGearGlow4, &ArtLowRoomGearGlow5, &ArtLowRoomGearGlow6, &ArtLowRoomGearGlow7,
    };
    static const SceneFilm *const tubes[2][FLICKERS] = {
        {&ArtMachineTubesLeftOn0, &ArtMachineTubesLeftOn1, &ArtMachineTubesLeftOn2, &ArtMachineTubesLeftOn3},
        {&ArtMachineTubesRightOn0, &ArtMachineTubesRightOn1, &ArtMachineTubesRightOn2, &ArtMachineTubesRightOn3},
    };
    bool fast = z_global(ZORK2_MACHINE_SPEED) == 1, low_room = carousel_stopped(1);
    if (room == ZORK2_MACHINE_ROOM) {
        unsigned flicker = scene_loop_step(fast ? FAST_FLICKER : SLOW_FLICKER) & (FLICKERS - 1);
        draw_scene_film(low_room ? &ArtMachineTubesLeftOff : &ArtMachineTubesRightOff, 16);
        draw_scene_film(tubes[low_room][flicker], 16);
        return;
    }
    if (room != ZORK2_LOW_ROOM && room != ZORK2_CAROUSEL) return;
    if (room == ZORK2_CAROUSEL && low_room) return;
    unsigned step = scene_loop_step(fast ? FAST_SHIFT : SLOW_SHIFT) & (STEPS - 1);
    if (room == ZORK2_LOW_ROOM && !low_room) {
        draw_scene_film(gear[step], 16);
        return;
    }
    const SceneFilm *const (*floor)[STEPS] = room == ZORK2_LOW_ROOM ? low_room_floor : carousel;
    for (unsigned part = 0; part < 3; part++) draw_scene_film(floor[part][step], 16);
}

static bool zork2_scenery(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    (void)targets;
    draw_moving_light(background);
    draw_cavern_moss(background);
    if (background == art_z2_cool_room) draw_cool_mist();
    if (room == ZORK2_CRYPT) {
        if (background == art_z2_crypt_dark || background == art_z2_crypt_secret_open) {
            if (focused == ZORK2_CRYPT_SECRET_DOOR) focus_feature_box(ZORK2_CRYPT_SECRET_DOOR, 103, 29, 35, 45, 3);
            return true;
        }
        if (focused == ZORK2_CRYPT_SECRET_DOOR && z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN))
            focus_feature_box(ZORK2_CRYPT_SECRET_DOOR, 103, 29, 35, 45, 4);
    }
    draw_spin_field(room);
    if (room == ZORK2_MENHIR_ROOM) draw_menhir(focused);
    // The princess sits on this rock until she wakes; it stays when she leaves.
    if (room == ZORK2_DRAGONS_LAIR)
        draw_room_item(0, &ArtLairRockSeat, item_bounds(&ArtLairRockSeat, (ScenePoint){158, 65}), true, false);
    if (room == ZORK2_MACHINE_ROOM && z_global(ZORK2_MACHINE_SPEED) == 1) {
        // The square button makes the flywheel spin faster; four frames blur its spokes.
        static const SceneFilm *const spins[] = {
            &ArtFlywheelSpin0, &ArtFlywheelSpin1, &ArtFlywheelSpin2, &ArtFlywheelSpin3,
        };
        draw_scene_film(spins[(room_art_frame() >> 2) & 3], 16);
    }
    return false;
}

static FigureView zork2_figure_view(unsigned object, unsigned room, unsigned parent) {
    // The serpent shows through the aquarium's glass.
    return room == ZORK2_AQUARIUM_ROOM && object == ZORK2_SERPENT && parent == ZORK2_AQUARIUM ? FIGURE_SHOWN
                                                                                                 : FIGURE_IF_PRESENT;
}

static void draw_ford_waterline(ScenePoint at) {
    // The dragon lies in the stream. Restore the actual scene water over the
    // lower silhouette so the body sits in the water without a ground shadow.
    const SceneSprite *pose = &ArtDragonFallen;
    int left = at.x - pose->width / 2, top = at.y - pose->height;
    for (int y = 19; y < pose->height; y++) {
        for (int x = 0; x < pose->width; x++) {
            int waterline = 20 + ((x / 6) % 3) + (x < 12 ? 1 : 0);
            if (y < waterline || !(pose->pixels[y * pose->width + x] & 0x8000)) continue;
            int sx = left + x, sy = top + y;
            if (sx >= 0 && sx < SCREEN_W && sy >= 15 && sy <= 90)
                pixel(sx, sy, art_z2_deep_ford[(sy - 5) * SCREEN_W + sx]);
        }
    }
    // Ripples where the body meets the current.
    draw_masked_pixels(left - 3, at.y - 9, ArtFordRipplesCurrent.width, ArtFordRipplesCurrent.height,
                       ArtFordRipplesCurrent.pixels, false);
}

static bool dragon_resting(unsigned room) {
    return room == ZORK2_DRAGON_ROOM && z_global(ZORK2_DRAGON_ANGER) < 2;
}

// A wisp of smoke from the dragon's nostril. Its head is higher when it stands.
static void draw_dragon_smoke(unsigned room, ScenePoint at) {
    enum { STEPS = 4, SMOKE_SHIFT = 3, SMOKE_LEFT = 50, RESTING_RISE = 50, STANDING_RISE = 61 };
    static const SceneFilm *const smoke[STEPS] = {
        &ArtDragonSmokeStep0, &ArtDragonSmokeStep1, &ArtDragonSmokeStep2, &ArtDragonSmokeStep3,
    };
    const SceneFilm *wisp = smoke[scene_loop_step(SMOKE_SHIFT) % STEPS];
    int rise = dragon_resting(room) ? RESTING_RISE : STANDING_RISE;
    SceneFilm placed = film_beside(wisp, at.x - SMOKE_LEFT - wisp->x, at.y - rise - wisp->y);
    draw_scene_film(&placed, 16);
}

static void zork2_figure_gear(unsigned object, unsigned room, ScenePoint at, const Targets *targets, unsigned focused) {
    if (object == ZORK2_DEAD_DRAGON && room == ZORK2_DEEP_FORD) {
        draw_ford_waterline(at);
        return;
    }
    if (object == ZORK2_DRAGON) {
        draw_dragon_smoke(room, at);
        return;
    }
    if (object == ZORK2_WIZARD) {
        // The wand is held in his raised hand and turns with him.
        const SceneSprite *wand = item_pose(1, ZORK2_WAND), *pose = &ArtWizardEncounter;
        if (!wand || z_parent(ZORK2_WAND) != ZORK2_WIZARD || !in_scene(targets, ZORK2_WAND)) return;
        enum { HOVER = 13, HAND_X = 22, HAND_Y = 11 };
        int top = at.y - HOVER - pose->height;
        if (top < 17) top = 17;
        bool mirrored = at.x > 129;
        int left = at.x - pose->width / 2 + (mirrored ? pose->width - HAND_X - wand->width : HAND_X);
        draw_masked_pixels(left, top + HAND_Y, wand->width, wand->height, wand->pixels, mirrored);
        if (focused == ZORK2_WAND) {
            report_focused(focused, left, top + HAND_Y, wand->width, wand->height);
            corners(focused, left - 1, top + HAND_Y - 1, wand->width + 2, wand->height + 2, 3);
        }
        return;
    }
    if (object != ZORK2_UNICORN_26) return;
    // The ribbon follows the unicorn's neck, and the key hangs from it until
    // removed. Both positions follow the smaller gazebo pose as well.
    bool near = room == ZORK2_GAZEBO_16;
    ScenePoint neck = near ? (ScenePoint){138, 65} : (ScenePoint){at.x - 11, at.y - 21};
    if (focused == ZORK2_RIBBON && in_scene(targets, ZORK2_RIBBON) &&
        z_parent(ZORK2_RIBBON) == ZORK2_UNICORN_26)
        focus_feature_box(ZORK2_RIBBON, neck.x - 4, neck.y - 3, 9, 6, 2);
    if (in_scene(targets, ZORK2_GOLD_KEY) && z_parent(ZORK2_GOLD_KEY) == ZORK2_UNICORN_26) {
        const SceneSprite *key = item_pose(1, ZORK2_GOLD_KEY);
        if (key) draw_room_item(ZORK2_GOLD_KEY, key, item_bounds(key, (ScenePoint){neck.x, neck.y + 5}),
                                false, focused == ZORK2_GOLD_KEY);
    }
}

static void zork2_props(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    draw_zork2_cues(room, background, targets, focused);
}

static unsigned zork2_placed_items(unsigned room, unsigned object, ScenePoint at, const Targets *targets,
                                   unsigned focused, ItemBounds *occupied, bool *drawn) {
    return room == ZORK2_WORKROOM ? draw_stand_spheres(object, at, targets, focused, occupied, drawn) : 0;
}

static bool zork2_animates(unsigned room, unsigned story_stage, unsigned previous_age) {
    bool finished_fade = room == ZORK2_LANDING && story_stage == 1 && previous_age == 63;
    bool finale = room == ZORK2_LANDING && (story_stage == 0 || (story_stage == 1 && room_art_finale_age() < 64));
    // Room 106 is only entered when taking the sphere drops the cage. The
    // story starts the poison gas in that same turn; there is no gas-free
    // prompt inside the cage.
    bool cage_gas = room == ZORK2_GAS_CAGE;
    bool robot_winding = room == ZORK2_MACHINE_ROOM && z_global(ZORK2_MACHINE_SPEED) == 1;
    return finished_fade ||
           (!(room_art_frame() & 3) && (finale || zork2_fuse_burning() || cage_gas || robot_winding));
}

static const SceneSprite *zork2_figure_pose(unsigned object, unsigned room) {
    switch (object) {
        case ZORK2_DRAGON:
            if (dragon_resting(room)) return &ArtDragonResting;
            break;
        case ZORK2_PRINCESS:
            // Release 63 sets this flag when the princess comes out of her trance.
            if (room == ZORK2_DRAGONS_LAIR && !z_global(ZORK2_PRINCESS_AWAKE)) return &ArtPrincessSeated;
            break;
        case ZORK2_CERBERUS:
            if (z_parent(ZORK2_DOG_COLLAR) == ZORK2_CERBERUS) return &ArtCerberusFriendlyEncounter;
            break;
        case ZORK2_UNICORN_26:
            if (room == ZORK2_GAZEBO_16) return &ArtUnicornGarden;
            break;
        default: break;
    }
    return NULL;
}

static bool zork2_figure_spot(unsigned object, unsigned room, bool at_home, ScenePoint *at) {
    // The princess stands up in her lair once she wakes, and follows the
    // player to the gazebo; the unicorn grazes at the garden's north end.
    if (object == ZORK2_PRINCESS && room == ZORK2_DRAGONS_LAIR && z_global(ZORK2_PRINCESS_AWAKE)) {
        *at = (ScenePoint){180, 85};
        return true;
    }
    if (object == ZORK2_PRINCESS && room == ZORK2_DRAGONS_LAIR) {
        // The seated pose rests against the rock at the back of the lair.
        *at = (ScenePoint){151, 64};
        return true;
    }
    if (at_home) return false;
    if (object == ZORK2_UNICORN_26 && room == ZORK2_NORTH_END_OF_GARDEN) {
        *at = (ScenePoint){151, 83};
        return true;
    }
    if (object == ZORK2_PRINCESS && room == ZORK2_GAZEBO_16) {
        *at = (ScenePoint){145, 85};
        return true;
    }
    return false;
}

static bool zork2_alternate_item(unsigned object) {
    return object == ZORK2_LIZARD && z_global(ZORK2_LIZARD_ASLEEP);
}

static ItemPlace zork2_place_item(unsigned room, unsigned object, const Targets *targets, ItemBounds *reserved) {
    (void)targets;
    (void)reserved;
    if ((object == ZORK2_BANK_PORTRAIT || object == ZORK2_SAPPHIRE_SPHERE) && story_touched(1, object))
        return PLACE_ELSEWHERE;
    // A cake set down beside the full pool lies on the bank.
    if (object == ZORK2_RED_CAKE && room == ZORK2_POOL_ROOM && z_parent(ZORK2_POOL_OF_TEARS) == room)
        return PLACE_ELSEWHERE;
    // The story marks the mat not-described only while it is slid under the door.
    if (room == ZORK2_TINY_ROOM && object == ZORK2_PLACE_MAT && !z_attr(object, ATTR_NO_DESCRIPTION))
        return PLACE_ELSEWHERE;
    return PLACE_DRAW;
}

// With the cobweb door open, the lizard's head is seen edge on.
static void zork2_place_pose(unsigned room, unsigned object, const Targets *targets, const SceneSprite **art,
                             ScenePoint *at) {
    (void)room;
    (void)targets;
    if (object != ZORK2_LIZARD || !z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN)) return;
    *at = (ScenePoint){151, 56};
    *art = z_global(ZORK2_LIZARD_ASLEEP) ? &ArtLizardDoorGuardedAsleep : &ArtLizardDoorGuardedAwake;
}

// The floating wizard leaves the floor free.
static bool zork2_keeps_floor(unsigned object) {
    return object != ZORK2_WIZARD;
}

static const RoomItem zork2_items[] = {
    ART(ZORK2_DRAGON_STATUETTE, StatuetteGold),
    ART(ZORK2_RUSTY_IRON_KEY, RustyKeyIron),
    ART(ZORK2_DEAD_SERPENT, DeadSerpentFloor),
    VARIANT(ZORK2_STEEL_BOX, SteelBoxClosedRest, SteelBoxOpenRest, ITEM_WHEN_OPEN),
    ART(ZORK2_MATCHBOOK, MatchbookFolded),
    ART(ZORK2_WAND, WandFloor),
    ART(ZORK2_RUBY_SPHERE, SphereRed),
    ART(ZORK2_DIAMOND_SPHERE, SphereClear),
    ART(ZORK2_SAPPHIRE_SPHERE, SphereBlue),
    ART(ZORK2_ORANGE_CAKE, CakeOrange),
    ART(ZORK2_OBSIDIAN_SPHERE, SphereBlack),
    VARIANT(ZORK2_GREEN_BOOK, BookGreenClosed, BookOpenPages, ITEM_WHEN_OPEN),
    ART(ZORK2_FLASK, VialClear),
    ART(ZORK2_CARD, LeafletFolded),
    ART(ZORK2_BANK_PORTRAIT, PortraitFloorRest),
    VARIANT(ZORK2_BLUE_BOOK, BookBlueClosed, BookOpenPages, ITEM_WHEN_OPEN),
    ART(ZORK2_WOODEN_CLUB, ClubWooden),
    ART(ZORK2_DOG_COLLAR, CollarLeather),
    ART(ZORK2_FLATHEAD_STAMP, StampFlathead),
    VARIANT(ZORK2_LIZARD, LizardHeadAwakeEmbedded, LizardHeadAsleepEmbedded, ITEM_WHEN_STORY),
    VARIANT(ZORK2_WOODEN_CHEST, ChestClosed, ChestOpen, ITEM_WHEN_OPEN),
    ART(ZORK2_GREEN_CAKE, CakeGreen),
    ART(ZORK2_RUBY_STAND, StandRuby),
    ART(ZORK2_DIAMOND_STAND, StandDiamond),
    ART(ZORK2_RUBY, RubyGem),
    ART(ZORK2_PLACE_MAT, PlaceMatWoven),
    ART(ZORK2_BLUE_CAKE, CakeBlue),
    ART(ZORK2_TEAPOT, TeapotChina),
    ART(ZORK2_PERFECT_ROSE, RoseFresh),
    VARIANT(ZORK2_SAFETY_DEPOSIT_BOX, SteelBoxClosedRest, SteelBoxOpenRest, ITEM_WHEN_OPEN),
    ART(ZORK2_GOLD_KEY, KeyGold),
    ART(ZORK2_CANDY, CandyPackage),
    ART(ZORK2_PEARL_NECKLACE, NecklacePearl),
    ART(ZORK2_BLUE_LABEL, BlueLabelFloor),
    ART(ZORK2_VIOLIN, ViolinStradivarius),
    ART(ZORK2_GAUDY_CROWN, CrownGaudy),
    ART(ZORK2_RED_CAKE, CakeRed),
    VARIANT(ZORK2_LAMP, LanternOff, LanternOn, ITEM_WHEN_LIT),
    ART(ZORK2_BROKEN_BRASS_LANTERN, BrokenLanternFloor),
    ART(ZORK2_BANK_BILLS, BillsStack),
    ART(ZORK2_NEWSPAPER, NewspaperFolded),
    ART(ZORK2_WATER_186, NewPropsWater),
    ART(ZORK2_OBSIDIAN_STAND, StandObsidian),
    VARIANT(ZORK2_PURPLE_BOOK, BookPurpleClosed, BookOpenPages, ITEM_WHEN_OPEN),
    ART(ZORK2_BLACK_STRING, FuseCoiled),
    ART(ZORK2_GRUE_REPELLENT, RepellentCan),
    ART(ZORK2_SAPPHIRE_STAND, StandSapphire),
    ART(ZORK2_BANK_BROCHURE, LeafletFolded),
    ART(ZORK2_SWORD, SwordFloor),
    ART(ZORK2_BRICK, BrickClay),
    VARIANT(ZORK2_WHITE_BOOK, BookWhiteClosed, BookOpenPages, ITEM_WHEN_OPEN),
    ART(ZORK2_MANGLED_CAGE, CageMangled),
    ART(ZORK2_GREEN_PIECE_OF_PAPER, GreenNotePaper),
    ART(ZORK2_ZORKMID_COIN, CoinZorkmid),
    ART(ZORK2_LETTER_OPENER, LetterOpenerSteel),
    ART(ZORK2_SALTY_WATER, NewPropsWater),
};

static const ItemPlacement zork2_placements[] = {
    {ZORK2_INSIDE_THE_BARROW, ZORK2_LAMP, ZORK2_INSIDE_THE_BARROW, {80, 82}, true, NULL},
    {ZORK2_INSIDE_THE_BARROW, ZORK2_SWORD, ZORK2_INSIDE_THE_BARROW, {146, 85}, true, NULL},
    {ZORK2_DREARY_ROOM, ZORK2_RUSTY_IRON_KEY, ZORK2_KEYHOLE_108, {102, 66}, false, &ArtRustyKeyInserted},
    {ZORK2_NARROW_LEDGE, ZORK2_ZORKMID_COIN, ZORK2_NARROW_LEDGE, {38, 72}, true, &ArtCoinLedge},
    {ZORK2_BANK_SMALL_ROOM, ZORK2_SAFETY_DEPOSIT_BOX, ZORK2_GNOME_OF_ZURICH, {153, 82}, true, NULL},
    {ZORK2_GAZEBO_16, ZORK2_PLACE_MAT, ZORK2_TABLE_178, {63, 63}, false, &ArtPlaceMatTable},
    {ZORK2_GAZEBO_16, ZORK2_LETTER_OPENER, ZORK2_TABLE_178, {55, 64}, false, &ArtLetterOpenerTable},
    {ZORK2_GAZEBO_16, ZORK2_NEWSPAPER, ZORK2_TABLE_178, {68, 61}, false, &ArtNewspaperTable},
    {ZORK2_GAZEBO_16, ZORK2_MATCHBOOK, ZORK2_TABLE_178, {38, 63}, false, &ArtMatchbookTable},
    {ZORK2_GAZEBO_16, ZORK2_TEAPOT, ZORK2_TABLE_178, {48, 61}, true, &ArtTeapotTable},
    {ZORK2_GUARDED_ROOM, ZORK2_LIZARD, ZORK2_GUARDED_ROOM, {175, 59}, false, NULL},
    {ZORK2_TINY_ROOM, ZORK2_PLACE_MAT, ZORK2_TINY_ROOM, {160, 84}, false, NULL},
    {ZORK2_TINY_ROOM, ZORK2_LETTER_OPENER, ZORK2_KEYHOLE_130, {136, 66}, false, &ArtLetterOpenerInserted},
    {ZORK2_TINY_ROOM, ZORK2_RUSTY_IRON_KEY, ZORK2_KEYHOLE_130, {137, 66}, false, &ArtRustyKeyInserted},
    {ZORK2_DREARY_ROOM, ZORK2_LETTER_OPENER, ZORK2_KEYHOLE_108, {101, 66}, false, &ArtLetterOpenerInserted},
    {ZORK2_CHAIRMANS_OFFICE, ZORK2_BANK_PORTRAIT, ZORK2_CHAIRMANS_OFFICE, {125, 59}, false, &ArtPortraitBanker},
    {ZORK2_DREARY_ROOM, ZORK2_SAPPHIRE_SPHERE, ZORK2_DREARY_ROOM, {143, 66}, false, NULL},
    {ZORK2_LIBRARY, ZORK2_PURPLE_BOOK, ZORK2_LIBRARY, {67, 82}, true, NULL},
    {ZORK2_LIBRARY, ZORK2_WHITE_BOOK, ZORK2_LIBRARY, {95, 82}, true, NULL},
    {ZORK2_LIBRARY, ZORK2_GREEN_BOOK, ZORK2_LIBRARY, {135, 84}, true, NULL},
    {ZORK2_LIBRARY, ZORK2_BLUE_BOOK, ZORK2_LIBRARY, {192, 82}, true, NULL},
    {ZORK2_DUSTY_ROOM, ZORK2_GAUDY_CROWN, ZORK2_BOX, {170, 59}, false, &ArtCrownSafe},
    {ZORK2_DUSTY_ROOM, ZORK2_CARD, ZORK2_BOX, {186, 59}, false, &ArtCardSafe},
    {ZORK2_AQUARIUM_ROOM, ZORK2_DIAMOND_SPHERE, ZORK2_AQUARIUM, {104, 74}, false, NULL},
    {ZORK2_AQUARIUM_ROOM, ZORK2_DEAD_SERPENT, ZORK2_AQUARIUM_ROOM, {105, 85}, true, NULL},
    {ZORK2_DINGY_CLOSET, ZORK2_MANGLED_CAGE, ZORK2_DINGY_CLOSET, {124, 84}, true, NULL},
    {ZORK2_TEA_ROOM, ZORK2_GREEN_CAKE, ZORK2_OBLONG_TABLE, {81, 59}, true, NULL},
    {ZORK2_TEA_ROOM, ZORK2_BLUE_CAKE, ZORK2_OBLONG_TABLE, {107, 61}, true, NULL},
    {ZORK2_POOL_ROOM, ZORK2_RED_CAKE, ZORK2_POOL_ROOM, {74, 86}, true, NULL},
    {ZORK2_TEA_ROOM, ZORK2_ORANGE_CAKE, ZORK2_OBLONG_TABLE, {134, 61}, true, NULL},
    {ZORK2_TEA_ROOM, ZORK2_RED_CAKE, ZORK2_OBLONG_TABLE, {158, 59}, true, NULL},
    {ZORK2_WORKROOM, ZORK2_RUBY_STAND, ZORK2_WORKBENCH, {78, 63}, true, NULL},
    {ZORK2_WORKROOM, ZORK2_SAPPHIRE_STAND, ZORK2_WORKBENCH, {143, 63}, true, NULL},
    {ZORK2_WORKROOM, ZORK2_OBSIDIAN_STAND, ZORK2_WORKBENCH, {116, 67}, true, NULL},
    {ZORK2_WORKROOM, ZORK2_DIAMOND_STAND, ZORK2_WORKBENCH, {102, 77}, true, NULL},
    {ZORK2_PENTAGRAM_ROOM, ZORK2_WAND, ZORK2_PENTAGRAM_ROOM, {148, 81}, true, NULL},
    {ZORK2_DRAGONS_LAIR, ZORK2_WOODEN_CHEST, ZORK2_DRAGONS_LAIR, {77, 82}, true, NULL},
};

static const ItemShelf zork2_shelves[] = {
    {ZORK2_PENTAGRAM_ROOM, ZORK2_PENTAGRAM, 80, 160, 79, 0, 0, true},
    {ZORK2_WORKROOM, ZORK2_WORKBENCH, 15, 225, 75, 0, 0, true},
    {ZORK2_GAZEBO_16, ZORK2_TABLE_178, 37, 74, 63, 12, 10, false},
    {ZORK2_TEA_ROOM, ZORK2_OBLONG_TABLE, 45, 205, 67, 0, 0, true},
    {ZORK2_DREARY_ROOM, ZORK2_TABLE_251, 106, 176, 68, 0, 0, true},
    {ZORK2_AQUARIUM_ROOM, ZORK2_AQUARIUM, 40, 155, 74, 0, 0, false},
    {ZORK2_DUSTY_ROOM, ZORK2_BOX, 156, 195, 59, 12, 10, false},
};

static const Encounter zork2_encounters[] = {
    FLOATING(ZORK2_WIZARD, 0, 171, 83, FACE_RIGHT, 13, true, WIZARD, RGB(117, 126, 190),
             &ArtWizardEncounter), // described floating
    GROUNDED(ZORK2_UNICORN_26, 0, 155, 82, FACE_RIGHT, UNICORN, RGB(166, 182, 184), &ArtUnicornEncounter),
    SWIMMING(ZORK2_SERPENT, ZORK2_AQUARIUM_ROOM, 98, 53, FACE_LEFT, SERPENT, RGB(110, 164, 147),
             &ArtSerpentSwimming), // swims in aquarium
    SWIMMING(ZORK2_DEAD_DRAGON, ZORK2_DEEP_FORD, 111, 83, FACE_LEFT, DRAGON_DOWN, RGB(146, 103, 80), &ArtDragonFallen),
    GROUNDED(ZORK2_CERBERUS, ZORK2_CERBERUS_ROOM, 145, 86, FACE_PLAYER, CERBERUS, RGB(138, 107, 94),
             &ArtCerberusEncounter),
    GROUNDED(ZORK2_ROBOT, ZORK2_MACHINE_ROOM, 112, 82, FACE_PLAYER, ROBOT, RGB(129, 148, 160), &ArtRobotEncounter),
    GROUNDED(ZORK2_GNOME_OF_ZURICH, ZORK2_BANK_SMALL_ROOM, 122, 84, FACE_RIGHT, GNOME, RGB(110, 152, 125),
             &ArtBankerEncounter),
    GROUNDED(ZORK2_PRINCESS, ZORK2_DRAGONS_LAIR, 156, 85, FACE_RIGHT, PRINCESS, RGB(173, 113, 147),
             &ArtPrincessEncounter),
    GROUNDED(ZORK2_DRAGON, ZORK2_DRAGON_ROOM, 138, 65, FACE_LEFT, DRAGON, RGB(185, 77, 60), &ArtDragonStanding),
    FLOATING(ZORK2_DEMON, ZORK2_PENTAGRAM_ROOM, 119, 83, FACE_PLAYER, 10, true, DEMON, RGB(149, 83, 123),
             &ArtDemonEncounter), // appears in the air
    GROUNDED(ZORK2_VOLCANO_GNOME, 0, 59, 80, FACE_RIGHT, GNOME, RGB(162, 110, 70), &ArtVolcanoGnomeEncounter),
};

static const RoomAnchor zork2_anchors[] = {
    {ZORK2_RIDDLE_ROOM, ZORK2_RIDDLE_DOOR, 118, 25, 93, 61},
    {ZORK2_MACHINE_ROOM, ZORK2_ROUND_BUTTON, 202, 26, 8, 10},
    {ZORK2_MACHINE_ROOM, ZORK2_TRIANGULAR_BUTTON, 211, 26, 8, 10},
    {ZORK2_MACHINE_ROOM, ZORK2_SQUARE_BUTTON, 220, 26, 8, 10},
    {ZORK2_TROPHY_ROOM, ZORK2_TROPHY_CABINET, 174, 18, 50, 55},
    {ZORK2_TROPHY_ROOM, ZORK2_WARNING_LABEL, 161, 54, 11, 7},
    {ZORK2_TROPHY_ROOM, ZORK2_DEGREE, 72, 18, 27, 21},
    {ZORK2_TROPHY_ROOM, ZORK2_USED_WANDS, 71, 43, 29, 19},
    {ZORK2_TROPHY_ROOM, ZORK2_SMALL_BOTTLES, 112, 47, 39, 15},
    {ZORK2_TROPHY_ROOM, ZORK2_NICKED_SWORDS, 113, 25, 40, 15},
    {ZORK2_WEST_VIEWING_ROOM, ZORK2_NORTH_WALL_50, 22, 26, 80, 30},
    {ZORK2_WEST_VIEWING_ROOM, ZORK2_EAST_WALL_145, 150, 15, 90, 50}, // east wall
    {ZORK2_WEST_VIEWING_ROOM, ZORK2_WEST_WALL_211, 0, 15, 25, 50},   // west wall edge

    // Zork II bridge and stream landmarks.
    {ZORK2_NARROW_TUNNEL, ZORK2_BRIDGE, 114, 43, 34, 14},
    {ZORK2_NARROW_TUNNEL, ZORK2_CHASM, 24, 47, 191, 39},
    {ZORK2_NARROW_TUNNEL, ZORK2_STREAM, 122, 67, 14, 20},
    {ZORK2_NARROW_TUNNEL, ZORK2_MOSSES, 28, 15, 184, 19},
    {ZORK2_FOOT_BRIDGE, ZORK2_BRIDGE, 2, 46, 218, 43},
    {ZORK2_FOOT_BRIDGE, ZORK2_CHASM, 10, 17, 64, 51},
    {ZORK2_GREAT_CAVERN, ZORK2_MOSSES, 8, 17, 224, 59},
    {ZORK2_SHALLOW_FORD, ZORK2_WATER_5, 22, 59, 196, 24},
    // In each mist room the player is inside the crystal sphere. Frame its
    // curved shell around the scene rather than an absent loose sphere sprite.
    {ZORK2_ROOM_OF_RED_MIST, ZORK2_SPHERE, 4, 18, 232, 72},
    {ZORK2_ROOM_OF_BLUE_MIST, ZORK2_SPHERE, 4, 18, 232, 72},
    {ZORK2_ROOM_OF_WHITE_MIST, ZORK2_SPHERE, 4, 18, 232, 72},

    // Zork II garden scene landmarks, including the unicorn's carried items.
    {ZORK2_NORTH_END_OF_GARDEN, ZORK2_GAZEBO_235, 178, 18, 54, 51},
    {ZORK2_NORTH_END_OF_GARDEN, ZORK2_MOSSES, 13, 15, 212, 18},
    {ZORK2_NORTH_END_OF_GARDEN, ZORK2_ROSES, 139, 46, 99, 21},
    {ZORK2_GAZEBO_16, ZORK2_TABLE_178, 35, 55, 41, 31},
    {ZORK2_GAZEBO_16, ZORK2_GAZEBO_235, 5, 15, 230, 69},
    {ZORK2_TOPIARY, ZORK2_HEDGE, 33, 32, 194, 47},
    {ZORK2_TOPIARY, ZORK2_UNICORN_154, 164, 19, 39, 23},
    {ZORK2_TOPIARY, ZORK2_MOSSES, 43, 15, 179, 15},
    {ZORK2_TOPIARY, ZORK2_ROSES, 2, 17, 41, 47},
    {ZORK2_FORMAL_GARDEN, ZORK2_MOSSES, 13, 15, 208, 17},

    // Zork II stream, well, pool, and room fixtures.
    {ZORK2_PATH_NEAR_STREAM, ZORK2_CHASM, 1, 18, 78, 71},
    {ZORK2_PATH_NEAR_STREAM, ZORK2_STREAM, 20, 39, 54, 49},
    {ZORK2_CIRCULAR_ROOM, ZORK2_WALL_WITH_ETCHINGS_9, 174, 30, 39, 35},
    {ZORK2_CIRCULAR_ROOM, ZORK2_WELL, 50, 43, 139, 38},
    {ZORK2_TOP_OF_WELL, ZORK2_WALL_WITH_ETCHINGS_191, 27, 78, 109, 13},
    {ZORK2_TOP_OF_WELL, ZORK2_WELL, 12, 37, 141, 52},
    {ZORK2_TEA_ROOM, ZORK2_OBLONG_TABLE, 31, 52, 185, 37},
    {ZORK2_POSTS_ROOM, ZORK2_WOODEN_POSTS, 7, 18, 226, 62},
    {ZORK2_POSTS_ROOM, ZORK2_CHASM, 40, 47, 36, 42},
    {ZORK2_POOL_ROOM, ZORK2_POOL_OF_TEARS, 41, 60, 164, 29},
    {ZORK2_POOL_ROOM, ZORK2_LEAK, 123, 17, 9, 48},
    {ZORK2_GAS_CAGE, ZORK2_STEEL_CAGE, 7, 18, 226, 69},
    {ZORK2_MARBLE_HALL, ZORK2_STREAM, 98, 49, 47, 15},
    {ZORK2_DEEP_FORD, ZORK2_WATER_5, 30, 66, 164, 20},
    {ZORK2_DEEP_FORD, ZORK2_CHASM, 7, 18, 226, 67},
    {ZORK2_DEEP_FORD, ZORK2_STREAM, 30, 66, 164, 20},
    {ZORK2_LEDGE_IN_RAVINE, ZORK2_CHASM, 2, 40, 46, 49},
    {ZORK2_DREARY_ROOM, ZORK2_NARROW_CRACK, 195, 17, 14, 59},
    {ZORK2_DREARY_ROOM, ZORK2_TABLE_251, 103, 60, 76, 26},
    {ZORK2_DRAGON_ROOM, ZORK2_BRIDGE, 1, 43, 88, 46}, // curved span and its stone supports
    {ZORK2_STONE_BRIDGE, ZORK2_BRIDGE, 29, 39, 189, 50},
    {ZORK2_STONE_BRIDGE, ZORK2_CHASM, 1, 20, 57, 69},
    {ZORK2_COOL_ROOM, ZORK2_BRIDGE, 97, 37, 108, 28},
    {ZORK2_WORKROOM, ZORK2_WORKBENCH, 2, 55, 236, 30},
    {ZORK2_AQUARIUM_ROOM, ZORK2_AQUARIUM, 35, 17, 123, 58},
    {ZORK2_DUSTY_ROOM, ZORK2_HOLE, 177, 47, 9, 3}, // the slot in the box's front door
    {ZORK2_DUSTY_ROOM, ZORK2_BOX, 150, 29, 48, 36},
    {ZORK2_DUSTY_ROOM, ZORK2_EXPLOSION_DEBRIS, 129, 61, 76, 14},
    {ZORK2_DEPOSITORY, ZORK2_CURTAIN_OF_LIGHT, 77, 26, 84, 38},
    {ZORK2_DEPOSITORY, ZORK2_LARGE_STONE_CUBE, 65, 49, 42, 37},
    {ZORK2_DEPOSITORY, ZORK2_NORTH_WALL_50, 8, 19, 222, 62},
    {ZORK2_BANK_SMALL_ROOM, ZORK2_EAST_WALL_145, 166, 24, 55, 58},
    {ZORK2_BANK_SMALL_ROOM, ZORK2_WEST_WALL_211, 16, 24, 55, 58},
    {ZORK2_BANK_SMALL_ROOM, ZORK2_NORTH_WALL_50, 75, 17, 90, 25},
    {ZORK2_BANK_SMALL_ROOM, ZORK2_SOUTH_WALL_199, 75, 61, 90, 24},
    {ZORK2_VAULT, ZORK2_EAST_WALL_145, 166, 24, 55, 58},
    {ZORK2_VAULT, ZORK2_WEST_WALL_211, 16, 24, 55, 58},
    {ZORK2_VAULT, ZORK2_NORTH_WALL_50, 75, 17, 90, 25},
    {ZORK2_VAULT, ZORK2_SOUTH_WALL_199, 75, 61, 90, 24},
    {ZORK2_EAST_VIEWING_ROOM, ZORK2_EAST_WALL_145, 166, 24, 55, 58},
    {ZORK2_EAST_VIEWING_ROOM, ZORK2_WEST_WALL_211, 16, 24, 55, 58},
    {ZORK2_EAST_VIEWING_ROOM, ZORK2_NORTH_WALL_50, 75, 17, 90, 25},
    {ZORK2_EAST_VIEWING_ROOM, ZORK2_SOUTH_WALL_199, 75, 61, 90, 24},
    {ZORK2_PENTAGRAM_ROOM, ZORK2_PENTAGRAM, 43, 52, 152, 37},
    {ZORK2_STAIRWAY_240, ZORK2_STAIRS, 149, 64, 73, 25},
    {ZORK2_ANGLED_ENTRY, ZORK2_STAIRS, 2, 20, 70, 68},
    {ZORK2_CERBERUS_ROOM, ZORK2_STAIRS, 14, 44, 72, 45},
    {ZORK2_CRYPT_ANTEROOM, ZORK2_CRYPT_DOOR, 76, 28, 29, 58},
    {ZORK2_CRYPT, ZORK2_MARBLE_CRYPT, 55, 34, 139, 33},
    {ZORK2_CRYPT, ZORK2_POLED_HEADS, 19, 41, 201, 27},
    // The Crypt looks south. Its own door, the way back north to the
    // anteroom, is behind the viewer, so it gets no box; the panel marked F
    // is the secret door, which the scenery frames.
    {ZORK2_ICE_ROOM, ZORK2_GLACIER, 0, 15, 113, 48},
};

static const ItemIcon zork2_icons[] = {
    {ZORK2_ORANGE_CAKE, CAKE, RGB(218, 144, 89)},
    {ZORK2_GREEN_CAKE, CAKE, SCENE_TEAL},
    {ZORK2_BLUE_CAKE, CAKE, RGB(96, 155, 198)},
    {ZORK2_RED_CAKE, CAKE, RGB(201, 105, 88)},
    {ZORK2_TEAPOT, POT, SCENE_TEAL},
    {ZORK2_WAND, WAND, SCENE_TEAL},
};

const RoomArt zork2_room_art = {
    .anchors = zork2_anchors,
    .anchor_count = sizeof(zork2_anchors) / sizeof(zork2_anchors[0]),
    .encounters = zork2_encounters,
    .encounter_count = sizeof(zork2_encounters) / sizeof(zork2_encounters[0]),
    .items = zork2_items,
    .item_count = sizeof(zork2_items) / sizeof(zork2_items[0]),
    .placements = zork2_placements,
    .placement_count = sizeof(zork2_placements) / sizeof(zork2_placements[0]),
    .shelves = zork2_shelves,
    .shelf_count = sizeof(zork2_shelves) / sizeof(zork2_shelves[0]),
    .icons = zork2_icons,
    .icon_count = sizeof(zork2_icons) / sizeof(zork2_icons[0]),
    .scenery = zork2_scenery,
    .figure_view = zork2_figure_view,
    .figure_gear = zork2_figure_gear,
    .props = zork2_props,
    .item_contents = draw_zork2_item_contents,
    .focused_contents = draw_zork2_item_contents,
    .placed_items = zork2_placed_items,
    .animates = zork2_animates,
    .figure_pose = zork2_figure_pose,
    .figure_spot = zork2_figure_spot,
    .alternate_item = zork2_alternate_item,
    .place_item = zork2_place_item,
    .place_pose = zork2_place_pose,
    .keeps_floor = zork2_keeps_floor,
};
