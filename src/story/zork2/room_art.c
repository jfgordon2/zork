#include "rules.h"
#include "ids.h"
#include "../../chapter.h"
#include "../../room_art.h"
#include "../../scene_art.h"
#include "../../scenes.h"
#include "../../ui/theme.h"

// Zork II's additions to a room scene: the menhir, the bucket and balloon,
// the stands' spheres, the cage's gas, the finale's glow, and what containers hold.

static void draw_zork2_item_contents(unsigned object, ItemBounds bounds,
                                    const Targets *targets, unsigned focused) {
    if (object == ZORK2_BRICK && z_parent(ZORK2_BLACK_STRING) == ZORK2_BRICK) {
        int x = bounds.x + bounds.width - 3, y = bounds.y + bounds.height / 2;
        fill(x - 3, y, 4, 1, SCENE_SHADOW);
        if (zork2_fuse_burning()) draw_fuse_spark(x, y);
        if (focused == ZORK2_BLACK_STRING) focus_feature_box(ZORK2_BLACK_STRING, x - 4, y - 6, 8, 10, 2);
        return;
    }
    if (object != ZORK2_STEEL_BOX && object != ZORK2_WOODEN_CHEST && object != ZORK2_PURPLE_BOOK) return;
    int center = bounds.x + bounds.width / 2, baseline = bounds.y + bounds.height;
    unsigned slot = 0, capacity = object == ZORK2_PURPLE_BOOK ? 1 : 4;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned child = targets->id[i];
        if (z_parent(child) != object) continue;
        const SceneSprite *art = item_pose(1, child);
        if (!art) continue;
        ScenePoint at = {center, baseline - (object == ZORK2_PURPLE_BOOK ? 3 : 7)};
        if (slot >= capacity) {
            // Show extra cargo in a separate inspection slot so the visible
            // contents keep their places even in an overfilled container.
            if (child != focused) continue;
            at.y -= 14;
        } else if (object != ZORK2_PURPLE_BOOK) {
            at.x += (slot & 1) ? 6 : -6;
            at.y -= (slot < 2) ? 5 : 0;
        }
        draw_contents_sprite(child, art, at, object == ZORK2_PURPLE_BOOK ? 12 : 10, object == ZORK2_PURPLE_BOOK ? 8 : 5,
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

    // Any crystal can be placed here. Additional occupants cluster around the base.
    static const int8_t shifts[] = {0, -14, 14, 28};
    unsigned rendered = 0;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned object = targets->id[i];
        if ((object != ZORK2_RUBY_SPHERE && object != ZORK2_DIAMOND_SPHERE &&
             object != ZORK2_SAPPHIRE_SPHERE && object != ZORK2_OBSIDIAN_SPHERE) ||
            z_parent(object) != stand) continue;
        const SceneSprite *art = item_pose(1, object);
        ScenePoint at = {stand_at.x + shifts[rendered], stand_at.y};
        if (!rendered) at.y -= socket_height;
        ItemBounds bounds = item_bounds(art, at);
        draw_room_item(object, art, bounds, rendered != 0, object == focused);
        occupied[rendered++] = bounds;
        drawn[object] = true;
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
    if (enchanted) {
        Color aura = RGB(119, 168, 143);
        tint_rect(bounds.x - 4, bounds.y + 7, bounds.width + 8, bounds.height - 14, aura, 1);
        tint_rect(bounds.x - 2, bounds.y + 10, bounds.width + 4, bounds.height - 20,
                  RGB(147, 190, 153), 2);
        for (int y = bounds.y + 9; y < bounds.y + bounds.height - 8; y += 5) {
            pixel(bounds.x - 2, y, aura);
            pixel(bounds.x + bounds.width + 1, y + 2, aura);
        }
    }
    draw_room_item(focused, art, bounds, position != 3, focused == ZORK2_MENHIR_84 || focused == ZORK2_MENHIR_166);
    if (position != 1)
        label(at.x - 1, bounds.y + art->height / 3, "F", enchanted ? RGB(157, 207, 167) : SCENE_EDGE);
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

static void draw_z2_bucket_bail(int center_x, int rim_y) {
    const Color iron_shadow = RGB(48, 48, 44);
    const Color iron = RGB(124, 126, 114);
    const Color iron_highlight = RGB(183, 166, 126);
    ScenePoint arch[] = {
        {center_x - 8, rim_y + 4}, {center_x - 8, rim_y + 1},
        {center_x - 5, rim_y - 3}, {center_x, rim_y - 5},
        {center_x + 5, rim_y - 3}, {center_x + 8, rim_y + 1},
        {center_x + 8, rim_y + 4}
    };
    for (unsigned i = 0; i + 1 < sizeof(arch) / sizeof(arch[0]); i++)
        scene_segment(arch[i], arch[i + 1], iron_shadow);
    for (unsigned i = 0; i + 1 < sizeof(arch) / sizeof(arch[0]); i++) {
        ScenePoint a = {arch[i].x + 1, arch[i].y};
        ScenePoint b = {arch[i + 1].x + 1, arch[i + 1].y};
        scene_segment(a, b, iron);
    }
    pixel(center_x, rim_y - 5, iron_highlight);
}

static void draw_z2_bucket_tether(int center_x, int end_y) {
    int length = end_y - 10 + 1;
    if (length <= 0) return;
    fill(center_x - 2, 10, 5, length, RGB(48, 37, 29));
    fill(center_x - 1, 10, 3, length, RGB(122, 82, 48));
    fill(center_x, 10, 1, length, RGB(194, 145, 81));
    for (int y = 12; y + 2 < end_y; y += 4) {
        pixel(center_x - 1, y, RGB(177, 126, 69));
        pixel(center_x + 1, y + 2, RGB(75, 52, 34));
    }
}

static void draw_zork2_bucket(unsigned room, const Targets *targets, unsigned focused) {
    if ((room != ZORK2_CIRCULAR_ROOM && room != ZORK2_TOP_OF_WELL) || !in_scene(targets, ZORK2_BUCKET) ||
        z_parent(ZORK2_BUCKET) != room)
        return;
    if (z_parent(ZORK2_PLAYER) == ZORK2_BUCKET) {
        const SceneSprite *rim = &ArtBucketPovRim;
        draw_room_item(ZORK2_BUCKET, rim, item_bounds(rim, (ScenePoint){120, 90}), false, focused == ZORK2_BUCKET);
        draw_vehicle_contents(52, targets, focused, (ScenePoint){65, 81}, 22, 6, 18, 11);
        if (z_parent(ZORK2_WATER_186) == ZORK2_BUCKET) {
            fill(111, 84, 18, 2, RGB(40, 75, 79));
            fill(108, 86, 24, 2, RGB(49, 91, 94));
            fill(112, 88, 16, 1, RGB(36, 69, 75));
            fill(117, 85, 9, 1, RGB(99, 140, 133));
            if (focused == ZORK2_WATER_186) focus_feature_box(ZORK2_WATER_186, 106, 82, 28, 9, 2);
        }
        return;
    }
    const SceneSprite *art = &ArtBucketWooden;
    ScenePoint at = room == ZORK2_TOP_OF_WELL ? (ScenePoint){82, 82} : (ScenePoint){141, 86};
    ItemBounds bounds = item_bounds(art, at);
    if (room == ZORK2_CIRCULAR_ROOM) {
        // From the foot chamber, the bucket hangs directly below the unseen
        // wellhead. The braided cable reaches the bail at the top of the scene.
        draw_z2_bucket_tether(at.x, bounds.y - 3);
    }
    draw_room_item(ZORK2_BUCKET, art, bounds, room == ZORK2_CIRCULAR_ROOM, focused == ZORK2_BUCKET);
    // The handle is raised while suspended and gives the rope a visible anchor.
    draw_z2_bucket_bail(at.x, bounds.y + 2);
    if (z_parent(ZORK2_WATER_186) == ZORK2_BUCKET) {
        // The story specifies a puddle, not a bucket filled to its rim.
        int y = bounds.y + 8;
        fill(at.x - 5, y, 10, 1, RGB(42, 83, 91));
        fill(at.x - 3, y + 1, 6, 1, RGB(79, 119, 128));
        if (focused == ZORK2_WATER_186) focus_feature_box(ZORK2_WATER_186, at.x - 7, y - 1, 14, 4, 2);
    }
    draw_vehicle_contents(52, targets, focused, (ScenePoint){at.x - 6, bounds.y + 10}, 6, 3, 5, 5);
}

static void wire_segment(ScenePoint a, ScenePoint b) { scene_segment(a, b, SCENE_STEEL); }

static void draw_z2_well_etchings(unsigned focused) {
    int left = 23, top = 63;
    for (int offset = 0; offset <= 34; offset += 7) {
        int x = left + offset;
        ScenePoint crest = {x + 2, top + offset / 9};
        scene_segment((ScenePoint){x, crest.y + 3}, crest, RGB(65, 59, 48));
        scene_segment(crest, (ScenePoint){x + 4, crest.y + 3}, RGB(134, 120, 94));
        pixel(x + 2, crest.y + 4, RGB(69, 63, 52));
    }
    if (focused == ZORK2_WALL_WITH_ETCHINGS_191)
        focus_feature_box(ZORK2_WALL_WITH_ETCHINGS_191, left - 2, top - 2, 43, 13, 2);
}

static void draw_zork2_balloon(unsigned room, const Targets *targets, unsigned focused) {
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
        wire_segment((ScenePoint){97, 19}, (ScenePoint){83, 70});
        wire_segment((ScenePoint){143, 19}, (ScenePoint){155, 70});
        draw_masked_pixels(canopy.x, 15, canopy.width, canopy.height - clipped_rows,
                           envelope->pixels + clipped_rows * canopy.width, false);
        if (focused == ZORK2_CLOTH_BAG)
            focus_feature_box(ZORK2_CLOTH_BAG, canopy.x - 1, 15, canopy.width + 2,
                              canopy.height - clipped_rows + 1, 3);
    } else if (aboard) {
        const SceneSprite *bag = &ArtBalloonClothBagDeflated;
        draw_room_item(ZORK2_CLOTH_BAG, bag, item_bounds(bag, (ScenePoint){90, 87}), false, focused == ZORK2_CLOTH_BAG);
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
        draw_vehicle_contents(169, targets, focused, (ScenePoint){62, 76}, 20, 6, 17, 10);
    } else draw_vehicle_contents(169, targets, focused, (ScenePoint){at.x - 6, 82}, 5, 3, 4, 4);
    int burner_x = aboard ? 173 : at.x, burner_y = aboard ? 78 : 81;
    if (z_parent(ZORK2_NEWSPAPER) == ZORK2_RECEPTACLE && in_scene(targets, ZORK2_NEWSPAPER)) {
        const SceneSprite *paper = &ArtBalloonNewspaperKindling;
        draw_contents_sprite(ZORK2_NEWSPAPER, paper, (ScenePoint){burner_x, burner_y},
                             aboard ? 15 : 8, aboard ? 18 : 9, focused == ZORK2_NEWSPAPER);
        if (z_attr(ZORK2_NEWSPAPER, ATTR_LIT)) {
            int flame_y = burner_y - (aboard ? 18 : 9);
            fill(burner_x + 2, flame_y + 1, 3, 4, RGB(210, 114, 43));
            fill(burner_x + 3, flame_y - 1, 1, 5, RGB(242, 190, 92));
            pixel(burner_x + 3, flame_y + 1, SCENE_CREAM);
        }
    }
    ScenePoint basket = aboard ? (ScenePoint){199, 78} : (ScenePoint){at.x + 9, 82};
    if (in_scene(targets, ZORK2_BRAIDED_WIRE)) {
        bool moored = (room == ZORK2_NARROW_LEDGE || room == ZORK2_WIDE_LEDGE) && z_global(ZORK2_BALLOON_TIED);
        ScenePoint end = moored ? (room == ZORK2_NARROW_LEDGE ? (ScenePoint){90, 43} : (ScenePoint){146, 78}) :
                                  (ScenePoint){basket.x + 13, basket.y + 10};
        ScenePoint bend = moored ? end : (ScenePoint){basket.x + 9, basket.y + 3};
        wire_segment(basket, bend);
        if (!moored) wire_segment(bend, end);
        int left = basket.x < end.x ? basket.x : end.x;
        int right = basket.x > end.x ? basket.x : end.x;
        int top = basket.y < end.y ? basket.y : end.y;
        int bottom = basket.y > end.y ? basket.y : end.y;
        if (focused == ZORK2_BRAIDED_WIRE) focus_feature_box(ZORK2_BRAIDED_WIRE, left - 2, top - 2,
                                              right - left + 5, bottom - top + 4, 2);
    }
    if (focused == ZORK2_RECEPTACLE) focus_feature_box(ZORK2_RECEPTACLE, burner_x - 8, burner_y - 2, 17,
                                         91 - (burner_y - 2), 2);
}

static void draw_zork2_cage(void) {
    tint_rect(0, 72, SCREEN_W, 18, RGB(144, 157, 134), 1);
    // The room is reached only after the cage drops. The transcript says the
    // gas starts immediately, so show it low behind the bars on every visit.
    tint_rect(0, 78, SCREEN_W, 10, RGB(123, 153, 91), 5);
    unsigned drift = (room_art_frame() >> 3) & 7;
    Color gas_edge = RGB(91, 128, 89), gas_light = RGB(144, 174, 105);
    for (int i = 0; i < 3; i++) {
        int y = 79 + i * 3;
        int offset = (int)((drift + i * 3) & 7);
        scene_segment((ScenePoint){3 + offset, y + 1}, (ScenePoint){22 + offset, y - 1}, gas_edge);
        scene_segment((ScenePoint){22 + offset, y - 1}, (ScenePoint){42 + offset, y + 1}, gas_light);
        scene_segment((ScenePoint){136 - offset, y + 1}, (ScenePoint){157 - offset, y - 1}, gas_edge);
        scene_segment((ScenePoint){157 - offset, y - 1}, (ScenePoint){179 - offset, y + 1}, gas_light);
    }
    for (int x = 23; x < SCREEN_W; x += 40) {
        fill(x, 17, 4, 73, RGB(48, 60, 63));
        fill(x + 1, 17, 1, 73, RGB(151, 167, 169));
        fill(x + 2, 17, 1, 73, RGB(88, 111, 117));
    }
    fill(0, 18, SCREEN_W, 3, RGB(73, 91, 95));
    fill(0, 87, SCREEN_W, 3, RGB(73, 91, 95));
}

// Each side of the oak door has its own keyhole and thin metal lid. A closed
// lid covers the keyhole; an open one hangs aside from its pivot above it.
static void draw_z2_keyhole_lid(int x, int y, bool lid_open) {
    Color edge = RGB(40, 30, 25), iron = RGB(96, 77, 63), light = RGB(132, 108, 88);
    if (lid_open) {
        fill(x, y - 1, 1, 3, RGB(18, 12, 10));
        pixel(x, y + 2, edge);
        pixel(x, y - 3, light);
        scene_segment((ScenePoint){x - 1, y - 3}, (ScenePoint){x - 3, y - 1}, iron);
        scene_segment((ScenePoint){x - 1, y - 2}, (ScenePoint){x - 3, y}, edge);
        pixel(x - 2, y - 3, light);
        return;
    }
    fill(x - 1, y - 2, 3, 5, iron);
    fill(x - 2, y - 1, 1, 3, iron);
    fill(x + 2, y - 1, 1, 3, edge);
    fill(x - 1, y + 3, 3, 1, edge);
    pixel(x + 2, y + 2, edge);
    fill(x - 1, y - 2, 2, 1, light);
    fill(x - 2, y - 1, 1, 2, light);
    pixel(x, y - 3, light);
}

static void draw_z2_oak_door_hardware(unsigned room, unsigned focused) {
    bool tiny = room == ZORK2_TINY_ROOM;
    bool open = z_attr(ZORK2_OAK_DOOR, ATTR_OPEN);
    unsigned lid = tiny ? ZORK2_METAL_LID_112 : ZORK2_METAL_LID_109;
    unsigned keyhole = tiny ? ZORK2_KEYHOLE_130 : ZORK2_KEYHOLE_108;
    // The door, grille and Tiny Room lock are painted into the shared door
    // views. The story sets the bolt lock within the door frame on both sides,
    // so the Dreary Room gets the same lock on the wall beside the latch edge:
    // a bolt across onto the shut door, retracted to a stub when it is open.
    if (!tiny) {
        Color edge = RGB(44, 33, 28), iron = RGB(88, 69, 57), light = RGB(116, 92, 75);
        fill(open ? 80 : 70, 40, open ? 8 : 18, 4, edge);
        fill(open ? 80 : 71, 41, open ? 7 : 16, 2, iron);
        fill(open ? 80 : 71, 41, open ? 7 : 16, 1, light);
    }
    int x = tiny ? 133 : 85, y = tiny ? 62 : 50;
    // Cover the original painted lid on the Tiny Room plate as well. Both
    // sides use the same iron and the keyhole is visible only with the lid open.
    Color edge = RGB(44, 33, 28), iron = RGB(88, 69, 57), light = RGB(116, 92, 75);
    Color shade = RGB(66, 51, 43);
    fill(x - 5, y - 6, 11, 12, edge);
    fill(x - 4, y - 5, 9, 10, iron);
    fill(x - 4, y - 5, 9, 1, light);
    fill(x - 4, y - 4, 1, 8, light);
    fill(x - 3, y + 4, 8, 1, shade);
    fill(x + 4, y - 4, 1, 8, shade);
    draw_z2_keyhole_lid(x, y, z_attr(lid, ATTR_OPEN));
    if (focused == ZORK2_OAK_DOOR) {
        if (tiny) focus_feature_box(focused, open ? 170 : 136, 19, open ? 17 : 50, 69, 3);
        else focus_feature_box(focused, open ? 8 : 30, 19, open ? 25 : 50, 69, 3);
    }
    if (focused == ZORK2_BARRED_WINDOW) {
        if (tiny) focus_feature_box(focused, open ? 173 : 148, 32, open ? 9 : 25, 15, 2);
        else focus_feature_box(focused, open ? 15 : 43, 32, open ? 10 : 23, 15, 2);
    }
    if (focused == keyhole || focused == lid) {
        if (tiny) focus_feature_box(focused, 128, 55, 12, 15, 2);
        else focus_feature_box(focused, 79, 43, 13, 14, 2);
    }
}

static void draw_z2_door_cobwebs(unsigned room) {
    int x = room == ZORK2_GUARDED_ROOM ? 142 : 182;
    int y = 22;
    Color silk = RGB(157, 148, 128);
    const ScenePoint spokes[] = {{x + 24, y + 1}, {x + 22, y + 8},
                                 {x + 14, y + 15}, {x + 5, y + 21}};
    for (unsigned i = 0; i < sizeof(spokes) / sizeof(*spokes); i++)
        scene_segment((ScenePoint){x, y}, spokes[i], silk);
    scene_segment((ScenePoint){x + 15, y + 1}, (ScenePoint){x + 13, y + 5}, silk);
    scene_segment((ScenePoint){x + 13, y + 5}, (ScenePoint){x + 8, y + 9}, silk);
    scene_segment((ScenePoint){x + 8, y + 9}, (ScenePoint){x + 3, y + 13}, silk);
}

static void draw_zork2_cues(unsigned room, const Targets *targets, unsigned focused) {
    draw_zork2_bucket(room, targets, focused);
    draw_zork2_balloon(room, targets, focused);
    if (room == ZORK2_TOP_OF_WELL) draw_z2_well_etchings(focused);
    if ((room == ZORK2_NARROW_LEDGE && in_scene(targets, ZORK2_HOOK_88)) || (room == ZORK2_WIDE_LEDGE &&
        in_scene(targets, ZORK2_HOOK_65))) {
        int x = room == ZORK2_NARROW_LEDGE ? 90 : 146, y = room == ZORK2_NARROW_LEDGE ? 43 : 78;
        fill(x - 2, y - 7, 4, 2, RGB(153, 120, 80));
        scene_segment((ScenePoint){x + 1, y - 6}, (ScenePoint){x + 1, y - 1}, SCENE_STEEL);
        scene_segment((ScenePoint){x + 1, y - 1}, (ScenePoint){x - 2, y + 1}, SCENE_STEEL);
        pixel(x - 2, y, SCENE_STEEL);
        if (focused == ZORK2_HOOK_88 || focused == ZORK2_HOOK_65)
            focus_feature_box(focused, x - 4, y - 9, 9, 13, 2);
    }
    if (room == ZORK2_GUARDED_ROOM || room == ZORK2_WORKSHOP) draw_z2_door_cobwebs(room);
    if (focused == ZORK2_COBWEB_DOOR && room == ZORK2_WORKSHOP)
        focus_feature_box(ZORK2_COBWEB_DOOR, 179, 16, 56, 65, 3);
    if (focused == ZORK2_COBWEB_DOOR && room == ZORK2_GUARDED_ROOM)
        focus_feature_box(ZORK2_COBWEB_DOOR, 137, 16, 66, 65, 3);
    if (room == ZORK2_DUSTY_ROOM && z_parent(ZORK2_BRICK) == ZORK2_HOLE) {
        // The charge occupies the chipped oblong hole in the safe's front door.
        draw_contents_sprite(ZORK2_BRICK, item_pose(1, ZORK2_BRICK), (ScenePoint){181, 51}, 11, 6,
                             focused == ZORK2_BRICK);
        if (z_parent(ZORK2_BLACK_STRING) == ZORK2_BRICK) {
            wire_segment((ScenePoint){182, 48}, (ScenePoint){186, 52});
            if (zork2_fuse_burning()) draw_fuse_spark(186, 52);
            if (focused == ZORK2_BLACK_STRING) focus_feature_box(ZORK2_BLACK_STRING, 180, 46, 9, 8, 2);
        }
    }
    if (room == ZORK2_MACHINE_ROOM && z_global(ZORK2_MACHINE_SPEED) == 1) {
        // The square-button order increases the whirring without changing the
        // robot's pose. Draw broad sound waves that remain legible in still
        // captures, while a four-frame pulse keeps the live scene animated.
        unsigned pulse = (room_art_frame() >> 2) & 3;
        Color glow = pulse & 1 ? RGB(255, 210, 120) : RGB(171, 222, 211);
        Color outer = pulse & 1 ? RGB(221, 159, 82) : RGB(124, 180, 172);
        for (int ring = 0; ring < 3; ring++) {
            int inset = 7 + ring * 5;
            int left = 96 - inset;
            int right = 144 + inset;
            int top = 47 - ring;
            int bottom = 71 + ring;
            Color wave = ring == 2 ? outer : glow;
            scene_segment((ScenePoint){left + 4, top}, (ScenePoint){left, top + 5}, wave);
            scene_segment((ScenePoint){left, top + 5}, (ScenePoint){left, bottom - 5}, wave);
            scene_segment((ScenePoint){left, bottom - 5}, (ScenePoint){left + 4, bottom}, wave);
            scene_segment((ScenePoint){right - 4, top}, (ScenePoint){right, top + 5}, wave);
            scene_segment((ScenePoint){right, top + 5}, (ScenePoint){right, bottom - 5}, wave);
            scene_segment((ScenePoint){right, bottom - 5}, (ScenePoint){right - 4, bottom}, wave);
        }
        int flicker = pulse & 1 ? 1 : 0;
        pixel(116, 43, SCENE_CREAM);
        pixel(121 + flicker, 44, glow);
        pixel(126, 43 + flicker, SCENE_CREAM);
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
    if (room == ZORK2_TINY_ROOM || room == ZORK2_DREARY_ROOM) draw_z2_oak_door_hardware(room, focused);
    if (room == ZORK2_ODDLY_ANGLED_ROOM_202 || room == ZORK2_ODDLY_ANGLED_ROOM_121 ||
        room == ZORK2_ODDLY_ANGLED_ROOM_242 || room == ZORK2_ODDLY_ANGLED_ROOM_75 ||
        room == ZORK2_ODDLY_ANGLED_ROOM_95 || room == ZORK2_ODDLY_ANGLED_ROOM_142 ||
            room == ZORK2_ODDLY_ANGLED_ROOM_185 || room == ZORK2_ODDLY_ANGLED_ROOM_226) {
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
        unsigned glow = finale_stage == 1 ? 64 - finale_age : 18 + ((room_art_frame() >> 2) & 7);
        Color color = RGB(24 + glow * 3, 80 + glow * 2, 38 + glow * 2);
        int drift = (room_art_frame() >> 3) & 3;
        for (int i = 0; i < 3; i++) {
            int y = 76 + i * 4;
            scene_segment((ScenePoint){8, y + drift}, (ScenePoint){34, y - 2}, color);
            scene_segment((ScenePoint){34, y - 2}, (ScenePoint){57, y + 2 - drift}, color);
            scene_segment((ScenePoint){57, y + 2 - drift}, (ScenePoint){83, y - 2}, color);
        }
    }
}

static bool zork2_scenery(unsigned room, const Color *background, const Targets *targets, unsigned focused) {
    (void)targets;
    if (room == ZORK2_CRYPT) {
        if (background == art_z2_crypt_dark || background == art_z2_crypt_secret_open) {
            if (!z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN)) label(119, 49, "F", RGB(92, 112, 101));
            if (focused == ZORK2_CRYPT_SECRET_DOOR) focus_feature_box(ZORK2_CRYPT_SECRET_DOOR, 103, 24, 35, 43, 3);
            return true;
        }
        if (focused == ZORK2_CRYPT_SECRET_DOOR && z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN))
            focus_feature_box(ZORK2_CRYPT_SECRET_DOOR, 100, 31, 40, 49, 4);
    }
    if (room == ZORK2_MENHIR_ROOM) draw_menhir(focused);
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
    // Broken, quiet ripples at the contact with the current.
    fill(left - 3, at.y - 5, 8, 1, RGB(55, 91, 104));
    fill(left + 5, at.y - 2, 12, 1, RGB(65, 100, 111));
    fill(left + 24, at.y - 1, 14, 1, RGB(55, 91, 104));
    fill(left + 45, at.y - 4, 16, 1, RGB(65, 100, 111));
}

static void zork2_figure_gear(unsigned object, unsigned room, ScenePoint at, const Targets *targets, unsigned focused) {
    if (object == ZORK2_DEAD_DRAGON && room == ZORK2_DEEP_FORD) {
        draw_ford_waterline(at);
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
    (void)background;
    if (in_scene(targets, ZORK2_WIZARD) && z_parent(ZORK2_WIZARD) == room &&
        z_parent(ZORK2_WAND) == ZORK2_WIZARD) {
        const SceneSprite *wand = item_pose(1, ZORK2_WAND);
        if (wand)
            draw_room_item(ZORK2_WAND, wand, item_bounds(wand, (ScenePoint){184, 47}), false, focused == ZORK2_WAND);
    }
    draw_zork2_cues(room, targets, focused);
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
            if (room == ZORK2_DRAGON_ROOM && z_global(ZORK2_DRAGON_ANGER) < 2) return &ArtDragonResting;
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
    // The story marks the mat not-described only while it is slid under the door.
    if (room == ZORK2_TINY_ROOM && object == ZORK2_PLACE_MAT && !z_attr(object, ATTR_NO_DESCRIPTION))
        return PLACE_ELSEWHERE;
    return PLACE_DRAW;
}

// With the cobweb door open, the lizard's head is seen in the doorway.
static void zork2_place_pose(unsigned room, unsigned object, const Targets *targets, const SceneSprite **art,
                             ScenePoint *at) {
    (void)room;
    (void)targets;
    if (object != ZORK2_LIZARD || !z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN)) return;
    *at = (ScenePoint){145, 54};
    *art = z_global(ZORK2_LIZARD_ASLEEP) ? &ArtLizardHeadAsleepOpen : &ArtLizardHeadAwakeOpen;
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
    {ZORK2_DREARY_ROOM, ZORK2_RUSTY_IRON_KEY, ZORK2_KEYHOLE_108, {75, 55}, false, NULL},
    {ZORK2_NARROW_LEDGE, ZORK2_ZORKMID_COIN, ZORK2_NARROW_LEDGE, {53, 66}, true, NULL},
    {ZORK2_BANK_SMALL_ROOM, ZORK2_SAFETY_DEPOSIT_BOX, ZORK2_GNOME_OF_ZURICH, {153, 82}, true, NULL},
    {ZORK2_GAZEBO_16, ZORK2_PLACE_MAT, ZORK2_TABLE_178, {63, 63}, false, &ArtPlaceMatTable},
    {ZORK2_GAZEBO_16, ZORK2_LETTER_OPENER, ZORK2_TABLE_178, {55, 64}, false, &ArtLetterOpenerTable},
    {ZORK2_GAZEBO_16, ZORK2_NEWSPAPER, ZORK2_TABLE_178, {68, 61}, false, &ArtNewspaperTable},
    {ZORK2_GAZEBO_16, ZORK2_MATCHBOOK, ZORK2_TABLE_178, {38, 63}, false, &ArtMatchbookTable},
    {ZORK2_GAZEBO_16, ZORK2_TEAPOT, ZORK2_TABLE_178, {48, 61}, true, &ArtTeapotTable},
    {ZORK2_GUARDED_ROOM, ZORK2_LIZARD, ZORK2_GUARDED_ROOM, {175, 59}, false, NULL},
    {ZORK2_TINY_ROOM, ZORK2_PLACE_MAT, ZORK2_TINY_ROOM, {160, 84}, false, NULL},
    {ZORK2_TINY_ROOM, ZORK2_LETTER_OPENER, ZORK2_KEYHOLE_130, {124, 65}, false, &ArtLetterOpenerInserted},
    {ZORK2_CHAIRMANS_OFFICE, ZORK2_BANK_PORTRAIT, ZORK2_CHAIRMANS_OFFICE, {125, 59}, false, &ArtPortraitBanker},
    {ZORK2_DREARY_ROOM, ZORK2_SAPPHIRE_SPHERE, ZORK2_DREARY_ROOM, {143, 66}, false, NULL},
    {ZORK2_LIBRARY, ZORK2_PURPLE_BOOK, ZORK2_LIBRARY, {67, 82}, true, NULL},
    {ZORK2_LIBRARY, ZORK2_WHITE_BOOK, ZORK2_LIBRARY, {95, 82}, true, NULL},
    {ZORK2_LIBRARY, ZORK2_GREEN_BOOK, ZORK2_LIBRARY, {135, 84}, true, NULL},
    {ZORK2_LIBRARY, ZORK2_BLUE_BOOK, ZORK2_LIBRARY, {192, 82}, true, NULL},
    {ZORK2_DUSTY_ROOM, ZORK2_GAUDY_CROWN, ZORK2_BOX, {170, 59}, false, &ArtCrownSafe},
    {ZORK2_DUSTY_ROOM, ZORK2_CARD, ZORK2_BOX, {186, 59}, false, &ArtCardSafe},
    {ZORK2_AQUARIUM_ROOM, ZORK2_DEAD_SERPENT, ZORK2_AQUARIUM_ROOM, {105, 85}, true, NULL},
    {ZORK2_DINGY_CLOSET, ZORK2_MANGLED_CAGE, ZORK2_DINGY_CLOSET, {124, 84}, true, NULL},
    {ZORK2_TEA_ROOM, ZORK2_GREEN_CAKE, ZORK2_OBLONG_TABLE, {81, 59}, true, NULL},
    {ZORK2_TEA_ROOM, ZORK2_BLUE_CAKE, ZORK2_OBLONG_TABLE, {107, 61}, true, NULL},
    {ZORK2_POOL_ROOM, ZORK2_RED_CAKE, ZORK2_POOL_ROOM, {74, 86}, true, NULL},
    {ZORK2_POOL_ROOM, ZORK2_ORANGE_CAKE, ZORK2_POOL_ROOM, {174, 86}, true, NULL},
    {ZORK2_TEA_ROOM, ZORK2_ORANGE_CAKE, ZORK2_OBLONG_TABLE, {134, 61}, true, NULL},
    {ZORK2_TEA_ROOM, ZORK2_RED_CAKE, ZORK2_OBLONG_TABLE, {158, 59}, true, NULL},
    {ZORK2_WORKROOM, ZORK2_RUBY_STAND, ZORK2_WORKBENCH, {78, 63}, true, NULL},
    {ZORK2_WORKROOM, ZORK2_SAPPHIRE_STAND, ZORK2_WORKBENCH, {143, 63}, true, NULL},
    {ZORK2_WORKROOM, ZORK2_OBSIDIAN_STAND, ZORK2_WORKBENCH, {116, 67}, true, NULL},
    {ZORK2_WORKROOM, ZORK2_DIAMOND_STAND, ZORK2_WORKBENCH, {102, 77}, true, NULL},
    {ZORK2_PENTAGRAM_ROOM, ZORK2_WAND, ZORK2_PENTAGRAM_ROOM, {148, 81}, true, NULL},
    {ZORK2_DRAGONS_LAIR, ZORK2_WOODEN_CHEST, ZORK2_DRAGONS_LAIR, {77, 82}, true, NULL},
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
    {ZORK2_RIDDLE_ROOM, ZORK2_RIDDLE_DOOR, 90, 29, 118, 59},
    {ZORK2_MACHINE_ROOM, ZORK2_ROUND_BUTTON, 202, 26, 8, 10},
    {ZORK2_MACHINE_ROOM, ZORK2_TRIANGULAR_BUTTON, 211, 26, 8, 10},
    {ZORK2_MACHINE_ROOM, ZORK2_SQUARE_BUTTON, 220, 26, 8, 10},
    {ZORK2_TROPHY_ROOM, ZORK2_TROPHY_CABINET, 174, 18, 50, 55},
    {ZORK2_TROPHY_ROOM, ZORK2_WARNING_LABEL, 161, 54, 11, 7},
    {ZORK2_TROPHY_ROOM, ZORK2_DEGREE, 71, 20, 31, 23},
    {ZORK2_TROPHY_ROOM, ZORK2_USED_WANDS, 70, 43, 36, 20},
    {ZORK2_TROPHY_ROOM, ZORK2_SMALL_BOTTLES, 112, 47, 39, 15},
    {ZORK2_TROPHY_ROOM, ZORK2_NICKED_SWORDS, 113, 25, 40, 15},
    {ZORK2_WEST_VIEWING_ROOM, ZORK2_NORTH_WALL_50, 23, 27, 91, 24},
    {ZORK2_WEST_VIEWING_ROOM, ZORK2_EAST_WALL_145, 150, 15, 90, 50}, // east wall
    {ZORK2_WEST_VIEWING_ROOM, ZORK2_WEST_WALL_211, 0, 15, 25, 50},   // west wall edge
    {ZORK2_STAIRWAY_240, ZORK2_STAIRWAY, 168, 53, 68, 37},

    // Zork II bridge and stream landmarks.
    {ZORK2_NARROW_TUNNEL, ZORK2_BRIDGE, 76, 48, 108, 20},
    {ZORK2_NARROW_TUNNEL, ZORK2_CHASM, 10, 38, 220, 42},
    {ZORK2_NARROW_TUNNEL, ZORK2_STREAM, 20, 66, 200, 17},
    {ZORK2_NARROW_TUNNEL, ZORK2_MOSSES, 28, 15, 184, 19},
    {ZORK2_FOOT_BRIDGE, ZORK2_BRIDGE, 84, 47, 83, 18},
    {ZORK2_FOOT_BRIDGE, ZORK2_CHASM, 8, 37, 224, 40},
    {ZORK2_GREAT_CAVERN, ZORK2_MOSSES, 8, 17, 224, 59},
    {ZORK2_SHALLOW_FORD, ZORK2_WATER_5, 19, 71, 186, 17},
    // In each mist room the player is inside the crystal sphere. Frame its
    // curved shell around the scene rather than an absent loose sphere sprite.
    {ZORK2_ROOM_OF_RED_MIST, ZORK2_SPHERE, 4, 18, 232, 72},
    {ZORK2_ROOM_OF_BLUE_MIST, ZORK2_SPHERE, 4, 18, 232, 72},
    {ZORK2_ROOM_OF_WHITE_MIST, ZORK2_SPHERE, 4, 18, 232, 72},

    // Zork II garden scene landmarks, including the unicorn's carried items.
    {ZORK2_NORTH_END_OF_GARDEN, ZORK2_GAZEBO_235, 178, 18, 54, 51},
    {ZORK2_NORTH_END_OF_GARDEN, ZORK2_MOSSES, 13, 15, 212, 18},
    {ZORK2_NORTH_END_OF_GARDEN, ZORK2_ROSES, 144, 55, 86, 25},
    {ZORK2_GAZEBO_16, ZORK2_TABLE_178, 24, 55, 54, 31},
    {ZORK2_GAZEBO_16, ZORK2_GAZEBO_235, 5, 15, 230, 69},
    {ZORK2_TOPIARY, ZORK2_HEDGE, 33, 32, 194, 47},
    {ZORK2_TOPIARY, ZORK2_UNICORN_154, 168, 26, 40, 36},
    {ZORK2_TOPIARY, ZORK2_MOSSES, 43, 15, 179, 15},
    {ZORK2_TOPIARY, ZORK2_ROSES, 12, 60, 79, 17},
    {ZORK2_FORMAL_GARDEN, ZORK2_MOSSES, 13, 15, 208, 17},
    {ZORK2_FORMAL_GARDEN, ZORK2_ROSES, 73, 50, 45, 19},
    {ZORK2_FORMAL_GARDEN, ZORK2_UNICORN_154, 49, 40, 24, 23},
    {ZORK2_FORMAL_GARDEN, ZORK2_GAZEBO_235, 131, 20, 26, 32},

    // Zork II stream, well, pool, and room fixtures.
    {ZORK2_PATH_NEAR_STREAM, ZORK2_CHASM, 1, 18, 78, 71},
    {ZORK2_PATH_NEAR_STREAM, ZORK2_STREAM, 20, 39, 54, 49},
    {ZORK2_CIRCULAR_ROOM, ZORK2_WALL_WITH_ETCHINGS_9, 174, 37, 43, 22},
    {ZORK2_CIRCULAR_ROOM, ZORK2_WELL, 50, 43, 139, 38},
    {ZORK2_CIRCULAR_ROOM, ZORK2_WATER_186, 128, 50, 20, 8},
    {ZORK2_TOP_OF_WELL, ZORK2_WELL, 4, 34, 150, 56},
    {ZORK2_TEA_ROOM, ZORK2_OBLONG_TABLE, 28, 48, 184, 30},
    {ZORK2_POSTS_ROOM, ZORK2_WOODEN_POSTS, 7, 18, 226, 62},
    {ZORK2_POSTS_ROOM, ZORK2_CHASM, 73, 37, 91, 41},
    {ZORK2_POOL_ROOM, ZORK2_POOL_OF_TEARS, 43, 62, 153, 23},
    {ZORK2_POOL_ROOM, ZORK2_LEAK, 113, 17, 20, 34},
    {ZORK2_GAS_CAGE, ZORK2_STEEL_CAGE, 7, 18, 226, 69},
    {ZORK2_MARBLE_HALL, ZORK2_STREAM, 98, 49, 47, 15},
    {ZORK2_DEEP_FORD, ZORK2_WATER_5, 9, 67, 222, 17},
    {ZORK2_DEEP_FORD, ZORK2_CHASM, 7, 18, 226, 67},
    {ZORK2_DEEP_FORD, ZORK2_STREAM, 9, 67, 222, 17},
    {ZORK2_LEDGE_IN_RAVINE, ZORK2_CHASM, 2, 20, 50, 68},
    {ZORK2_DREARY_ROOM, ZORK2_NARROW_CRACK, 210, 19, 21, 54},
    {ZORK2_DREARY_ROOM, ZORK2_TABLE_251, 80, 58, 90, 30},
    {ZORK2_DRAGON_ROOM, ZORK2_BRIDGE, 1, 43, 88, 46}, // curved span and its stone supports
    {ZORK2_STONE_BRIDGE, ZORK2_BRIDGE, 60, 40, 130, 49},
    {ZORK2_STONE_BRIDGE, ZORK2_CHASM, 1, 20, 57, 69},
    {ZORK2_COOL_ROOM, ZORK2_BRIDGE, 45, 54, 145, 22},
    {ZORK2_WORKROOM, ZORK2_WORKBENCH, 16, 50, 208, 33},
    {ZORK2_WORKROOM, ZORK2_ARCANE_ITEM, 177, 34, 48, 35},
    {ZORK2_AQUARIUM_ROOM, ZORK2_AQUARIUM, 34, 16, 154, 60},
    {ZORK2_DUSTY_ROOM, ZORK2_HOLE, 195, 50, 17, 9},
    {ZORK2_DUSTY_ROOM, ZORK2_BOX, 150, 30, 46, 38},
    {ZORK2_DUSTY_ROOM, ZORK2_EXPLOSION_DEBRIS, 143, 62, 71, 13},
    {ZORK2_DEPOSITORY, ZORK2_CURTAIN_OF_LIGHT, 34, 18, 172, 60},
    {ZORK2_DEPOSITORY, ZORK2_LARGE_STONE_CUBE, 72, 44, 97, 39},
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
    {ZORK2_PENTAGRAM_ROOM, ZORK2_PENTAGRAM, 48, 55, 145, 34},
    {ZORK2_STAIRWAY_240, ZORK2_STAIRS, 157, 48, 77, 39},
    {ZORK2_ANGLED_ENTRY, ZORK2_STAIRS, 2, 20, 70, 68},
    {ZORK2_CERBERUS_ROOM, ZORK2_STAIRS, 15, 30, 72, 58},
    {ZORK2_CRYPT_ANTEROOM, ZORK2_CRYPT_DOOR, 88, 30, 50, 59},
    {ZORK2_CRYPT, ZORK2_MARBLE_CRYPT, 55, 34, 139, 33},
    {ZORK2_CRYPT, ZORK2_POLED_HEADS, 18, 45, 204, 28},
    {ZORK2_CRYPT, ZORK2_CRYPT_DOOR, 87, 22, 68, 52},
    {ZORK2_ICE_ROOM, ZORK2_GLACIER, 0, 15, 114, 53},
};

static const ItemIcon zork2_icons[] = {
    {ZORK2_ORANGE_CAKE, CAKE, RGB(218, 144, 89)},
    {ZORK2_GREEN_CAKE, CAKE, SCENE_TEAL},
    {ZORK2_BLUE_CAKE, CAKE, RGB(96, 155, 198)},
    {ZORK2_RED_CAKE, CAKE, RGB(201, 105, 88)},
    {ZORK2_TEAPOT, POT, SCENE_TEAL},
    {ZORK2_WAND, WAND, SCENE_TEAL},
    {ZORK2_RUBY_SPHERE, GEM, SCENE_TEAL},
    {ZORK2_DIAMOND_SPHERE, GEM, SCENE_TEAL},
    {ZORK2_SAPPHIRE_SPHERE, GEM, SCENE_TEAL},
    {ZORK2_OBSIDIAN_SPHERE, GEM, SCENE_TEAL},
    {ZORK2_SPHERE, GEM, SCENE_TEAL},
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
