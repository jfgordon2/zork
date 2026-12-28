#include "rules.h"
#include "ids.h"
#include "../../chapter.h"
#include "../../scenes.h"

// Zork II's room backgrounds, and the story state they and other screens read.

bool zork2_fuse_burning(void) {
    // Release 63: C-TABLE is global27, forty 6-byte clock records.
    // I-FUSE is packed routine21855. Countdown zero means already fired.
    const uint8_t *data = z_dynamic();
    unsigned base = z_global(ZORK2_CLOCK_TABLE), size = z_dynamic_size();
    if (base + 240 > size) return false;
    for (unsigned offset = 0; offset < 240; offset += 6) {
        const uint8_t *p = data + base + offset;
        unsigned enabled = p[0] * 256u + p[1], ticks = p[2] * 256u + p[3];
        if (enabled == 1 && ticks && ticks < 0x8000 && p[4] * 256u + p[5] == 21855) return true;
    }
    return false;
}

bool zork2_volcano_escape_open(void) {
    return z_global(ZORK2_VOLCANO_ESCAPE_OPEN) != 0;
}

static bool zork2_crypt_has_light(void) {
    // The Crypt keeps the story's LIT global set to expose its faint secret-door cue.
    // Actual carried/local light sources still determine which artwork is appropriate.
    static const uint8_t sources[] = {ZORK2_MATCHBOOK, ZORK2_LAMP, ZORK2_NEWSPAPER};
    for (unsigned i = 0; i < sizeof(sources) / sizeof(*sources); i++) {
        if (!z_attr(sources[i], ATTR_LIT)) continue;
        unsigned parent = z_parent(sources[i]);
        for (unsigned depth = 0; parent && depth < 16; depth++) {
            if (parent == ZORK2_CRYPT || parent == ZORK2_PLAYER) return true;
            if (z_attr(parent, ATTR_CONTAINER) && !z_attr(parent, ATTR_OPEN) &&
                !story_transparent(1, parent)) break;
            parent = z_parent(parent);
        }
    }
    return false;
}

static const Color *zork2_location_art(void) {
    unsigned room = z_global(Z_GLOBAL_LOCATION);
    switch (room) {
        case ZORK2_TOPIARY:
            if (z_global(ZORK2_TOPIARY_CLOSING)) return art_z2_topiary_closing;
            if (z_global(ZORK2_TOPIARY_MOVED)) return art_z2_topiary_moved;
            break;
        case ZORK2_VOLCANO_NEAR_WIDE_LEDGE:
            if (z_attr(ZORK2_WIDE_LEDGE, ATTR_RUINED)) return art_z2_volcano_collapsed;
            break;
        case ZORK2_ROOM_OF_RED_MIST:
            // The Red Mist has a separate illustration for the story's
            // "You see only darkness" state; the normal view shows the room.
            return zork2_mist_view_dark() ? art_z2_mist_red_dark : art_z2_mist_red;
        case ZORK2_RIDDLE_ROOM:
            return z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN) ? art_z2_riddle_room_238_open : art_z2_riddle_room_238;
        case ZORK2_TOP_OF_WELL: return art_z2_well_top;
        case ZORK2_NARROW_LEDGE: return zork2_volcano_escape_open() ? art_z2_narrow_ledge_escape : art_z2_narrow_ledge;
        case ZORK2_ANGLED_ENTRY: return z_global(ZORK2_DIAMOND_SOLVED) ? art_z2_angled_entry_open : art_z2_angled_entry;
        // Same glassy room as 242; the floor window is drawn by room_visuals.c.
        case ZORK2_ODDLY_ANGLED_ROOM_95: case ZORK2_ODDLY_ANGLED_ROOM_142: case ZORK2_ODDLY_ANGLED_ROOM_185:
        case ZORK2_ODDLY_ANGLED_ROOM_226: return art_z2_angled_northeast;
        case ZORK2_GUARDED_ROOM:
            return z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN) ? art_z2_guarded_open : art_z2_guarded_room;
        case ZORK2_MARBLE_HALL: return z_global(ZORK2_MARBLE_SHORTCUT_OPEN) ? art_z2_marble_open : art_z2_marble_hall;
        case ZORK2_PATH_NEAR_STREAM:
            return z_global(ZORK2_MARBLE_SHORTCUT_OPEN) ? art_z2_stream_path_open : art_z2_stream_path;
        case ZORK2_WORKSHOP: return z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN) ? art_z2_workshop_open : art_z2_workshop;
        case ZORK2_TINY_ROOM: return z_attr(ZORK2_OAK_DOOR, ATTR_OPEN) ? art_z2_tiny_open : art_z2_tiny_room;
        case ZORK2_DREARY_ROOM: return z_attr(ZORK2_OAK_DOOR, ATTR_OPEN) ? art_z2_dreary_open : art_z2_dreary_room;
        case ZORK2_WIZARDS_QUARTERS: {
            static const Color *const looks[] = {art_z2_quarters_cave, art_z2_quarters_cave,
                art_z2_quarters_louis, art_z2_quarters_bunks, art_z2_quarters_hammock,
                art_z2_quarters_austere, art_z2_quarters_arabian, art_z2_quarters_spaceship,
                art_z2_quarters_clouds};
            return looks[zork2_quarters()];
        }
        case ZORK2_POOL_ROOM: return z_parent(ZORK2_POOL_OF_TEARS) == ZORK2_POOL_ROOM ? art_z2_pool : art_z2_pool_dry;
        case ZORK2_GAS_CAGE: return art_z2_closet;
        case ZORK2_CRYPT:
            if (zork2_crypt_has_light())
                return z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN) ? art_z2_crypt_open : art_z2_crypt;
            return z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN) ? art_z2_crypt_secret_open : art_z2_crypt_dark;
        case ZORK2_ICE_ROOM: return z_parent(ZORK2_GLACIER) == ZORK2_ICE_ROOM ? art_z2_ice_room : art_z2_ice_melted;
        case ZORK2_DUSTY_ROOM:
            return z_parent(ZORK2_EXPLOSION_DEBRIS) == ZORK2_DUSTY_ROOM ? art_z2_safe_blast : art_z2_dusty_room;
        default: break;
    }
    static const struct { unsigned room; const Color *art; } scenes[] = {
#define SCENE_ZORK2_ROOM(name, room) {room, art_##name},
#include "scenes.def"
    };
    for (unsigned i = 0; i < sizeof(scenes) / sizeof(*scenes); i++)
        if (scenes[i].room == room) return scenes[i].art;
    return NULL;
}

const Color *zork2_scene(const char *room) {
    const Color *art = zork2_location_art();
    if (art) return art;
    if (z_global(Z_GLOBAL_LOCATION) == ZORK2_AQUARIUM_ROOM)
        return z_parent(ZORK2_SERPENT) == ZORK2_AQUARIUM ? art_aquarium : art_aquarium_broken;
    if (text_equal(room, "Inside the Barrow")) return art_barrow;
    if (text_equal(room, "Riddle Room"))
        return z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN) ? art_riddle_room_open : art_riddle_room;
    if (text_equal(room, "Carousel Room")) return art_carousel;
    if (text_equal(room, "Tea Room")) return art_tea;
    if (text_equal(room, "Great Cavern")) return art_great_cavern;
    if (text_equal(room, "Wizard's Workroom")) return art_workroom;
    if (text_equal(room, "Pentagram Room")) return art_pentagram_room;
    if (text_equal(room, "Vault")) return art_bank_vault;
    if (z_global(Z_GLOBAL_LOCATION) == ZORK2_BANK_SMALL_ROOM) return art_bank_small_room;
    if (text_equal(room, "Safety Depository")) return art_bank_depository;
    if (text_equal(room, "Cerberus Room")) return art_cerberus_room;
    if (text_equal(room, "Crypt Anteroom"))
        return z_attr(ZORK2_CRYPT_DOOR, ATTR_OPEN) ? art_crypt_anteroom_open : art_crypt_anteroom;
    if (text_equal(room, "Menhir Room")) return art_menhir_room;
    if (text_equal(room, "Dragon Room")) return art_dragon_room;
    if (text_equal(room, "Machine Room")) return art_robot_machine;
    return NULL;
}

static bool zork2_target_hidden(unsigned id, unsigned here) {
    // The path follows the ravine edge without a bridge in view.
    if (id == ZORK2_BRIDGE && here == ZORK2_PATH_NEAR_STREAM) return true;
    // Object 154 is the static, unicorn-shaped hedge. The live unicorn is
    // object 26 and appears in the North End only after leaving the gazebo.
    // Don't offer the hedge proxy in the Gazebo, central garden, or North End
    // where no such topiary is drawn; the live actor is selectable in the
    // North End when the story state places it there.
    if (id == ZORK2_UNICORN_154 &&
        (here == ZORK2_GAZEBO_16 || here == ZORK2_FORMAL_GARDEN || here == ZORK2_NORTH_END_OF_GARDEN)) return true;
    // The Kennel's local list cites the Menhir Room's stone; the Kennel text
    // and art show only bones and the dog collar.
    if (id == ZORK2_MENHIR_84 && here == ZORK2_KENNEL) return true;
    // These remote demon-order targets are elsewhere in the dungeon.
    return here == ZORK2_PENTAGRAM_ROOM &&
           (id == ZORK2_MENHIR_166 || id == ZORK2_CERBERUS_208 || id == ZORK2_TROPHY_CABINET_222);
}

// The outline of the crypt door is visible by its glow.
const StoryTargetRules zork2_targets = {
    .hidden = zork2_target_hidden, .dark_room = ZORK2_CRYPT, .dark_glow = ZORK2_CRYPT_SECRET_DOOR,
};
