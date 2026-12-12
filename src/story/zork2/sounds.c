#include "rules.h"
#include "../sounds.h"
#include "../../chapter.h"
#include "../../travel_rules.h"
#include "../../zmachine.h"

// Zork II's sound effects: the cues its story events and objects play, which
// trilogy.c asks for at fixed points among the generic cues (story/sounds.h).

static const uint8_t sphere_ids[] = {ZORK2_RUBY_SPHERE, ZORK2_DIAMOND_SPHERE, ZORK2_SAPPHIRE_SPHERE};
static uint8_t sphere_parent_before[sizeof(sphere_ids)];
static bool teapot_full_before;

static void zork2_before_turn(unsigned room) {
    teapot_full_before = z_parent(ZORK2_WATER_186) == ZORK2_TEAPOT;
    if (room == ZORK2_WORKROOM)
        for (unsigned i = 0; i < sizeof(sphere_ids); i++)
            sphere_parent_before[i] = z_parent(sphere_ids[i]);
}

// The end of the game, and the balloon crashing.
static AudioCue opening_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if (after == ZORK2_LANDING && text_has(response, "conquered the Wizard of Frobozz")) return AUDIO_CUE_VICTORY;
    if ((text_has(response, "the balloon did not survive") ||
         text_has(response, "crash into the jagged cliffs of the Flathead Mountains") ||
         text_has(response, "Sadly, you were still attached to the ledge")))
        return AUDIO_CUE_WRECK;
    return AUDIO_CUE_NONE;
}

// The balloon, the carousel, the dragon, the wizard's workroom and the bank.
static AudioCue event_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if (turn_room != after) {
        if (z_parent(chapters[1].player) == ZORK2_BALLOON) {
            if (text_has(response, "The balloon rises slowly from the ground.") ||
                text_has(response, "The balloon leaves the ledge."))
                return AUDIO_CUE_BALLOON_LIFT;
            if (text_has(response, "The balloon lands."))
                return AUDIO_CUE_BALLOON_LAND;
        }
        if ((after == ZORK2_CAROUSEL && text_has(response, "A loud whirring sound comes from all around")) ||
            (turn_room == ZORK2_CAROUSEL && text_has(response, "This room is very disorienting.")))
            return AUDIO_CUE_CAROUSEL;
    }
    if (turn_room != ZORK2_CERBERUS_ROOM && after == ZORK2_CERBERUS_ROOM &&
        !visited_has(turn->visited, ZORK2_CERBERUS_ROOM) &&
        z_parent(ZORK2_CERBERUS) == after && z_parent(ZORK2_DOG_COLLAR) != ZORK2_CERBERUS &&
        text_has(response, "vicious-looking dog guarding the entrance"))
        return AUDIO_CUE_CERBERUS_ARRIVAL;
    if (turn_room == ZORK2_DRAGON_ROOM && after == ZORK2_STONE_BRIDGE &&
        z_parent(ZORK2_DRAGON) == after && text_has(response, "The dragon follows you"))
        return AUDIO_CUE_DRAGON_PURSUIT;
    if (after == ZORK2_ICE_ROOM && text_has(response, "He roars a challenge!") &&
        text_has(response, "melting of the ice has revealed a passage"))
        return AUDIO_CUE_DRAGON;
    if (turn_room == ZORK2_RIDDLE_ROOM && after == ZORK2_RIDDLE_ROOM &&
        z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN) &&
        text_has(response, "a deafening clap of thunder and the stone door quietly swings open"))
        return AUDIO_CUE_RIDDLE;
    if (turn_room == ZORK2_POOL_ROOM && after == ZORK2_POOL_ROOM &&
        z_parent(ZORK2_POOL_OF_TEARS) != ZORK2_POOL_ROOM &&
        text_has(response, "Most of the pool evaporates"))
        return AUDIO_CUE_POOL_HISS;
    if (turn_room == ZORK2_MACHINE_ROOM && after == ZORK2_MACHINE_ROOM &&
        (text_has(response, "A dull thump is heard in the distance.") ||
         text_has(response, "The whirring increases in intensity.")))
        return AUDIO_CUE_ROBOT_MACHINE;
    if (text_has(response, "The spray smells like a mixture of old socks and burning rubber."))
        return AUDIO_CUE_REPELLENT;
    if (turn_room == ZORK2_MENHIR_ROOM && after == ZORK2_MENHIR_ROOM &&
        text_has(response, "The menhir floats majestically into the air"))
        return AUDIO_CUE_SPELL;
    if (turn_room == ZORK2_DUSTY_ROOM && after != ZORK2_DUSTY_ROOM &&
        text_has(response, "explosion nearby"))
        return AUDIO_CUE_BLAST;
    if (z_parent(chapters[1].player) == ZORK2_BUCKET &&
        ((turn_room == ZORK2_CIRCULAR_ROOM && after == ZORK2_TOP_OF_WELL && text_has(response, "bucket rises")) ||
         (turn_room == ZORK2_TOP_OF_WELL && after == ZORK2_CIRCULAR_ROOM && text_has(response, "bucket descends"))))
        return AUDIO_CUE_WELL;
    if (!teapot_full_before && z_parent(ZORK2_WATER_186) == ZORK2_TEAPOT &&
        text_has(response, "The teapot is now full of water."))
        return AUDIO_CUE_FILL;
    if (turn_room == ZORK2_PENTAGRAM_ROOM && after == ZORK2_PENTAGRAM_ROOM &&
        text_has(response, "resolves into a large and somewhat formidable looking demon"))
        return AUDIO_CUE_DEMON;
    if (turn_room == ZORK2_PENTAGRAM_ROOM && after == ZORK2_PENTAGRAM_ROOM &&
        text_has(turn->command, "menhir") &&
        text_has(response, "My little finger alone was enough") &&
        text_has(response, "his agreement fulfilled"))
        return AUDIO_CUE_MENHIR;
    if ((turn_room == ZORK2_NARROW_LEDGE || turn_room == ZORK2_WIDE_LEDGE) &&
        (text_has(response, "balloon is fastened to the hook") ||
         text_has(response, "wire falls off of the hook")))
        return AUDIO_CUE_TETHER;
    if (turn_room == ZORK2_CERBERUS_ROOM && z_parent(ZORK2_DOG_COLLAR) == ZORK2_CERBERUS &&
        text_has(response, "The creature whines happily"))
        return AUDIO_CUE_COLLAR;
    if (turn_room == ZORK2_WORKROOM &&
        text_has(response, "The three spheres begin to vibrate") &&
        text_has(response, "rests a strange black sphere"))
        return AUDIO_CUE_FUSION;
    if (turn_room == ZORK2_WORKROOM && after == ZORK2_WORKROOM) {
        for (unsigned i = 0; i < sizeof(sphere_ids); i++) {
            unsigned parent = z_parent(sphere_ids[i]);
            if (parent != sphere_parent_before[i] && (parent == ZORK2_RUBY_STAND || parent == ZORK2_DIAMOND_STAND ||
                parent == ZORK2_SAPPHIRE_STAND))
                return AUDIO_CUE_STAND;
        }
    }
    if (cage_transfer(1, turn_room, after) &&
        (text_has(response, "a solid steel cage falls") || text_has(response, "cage shakes and is hurled")))
        return AUDIO_CUE_CAGE;
    if (((turn_room == ZORK2_NARROW_LEDGE && after == ZORK2_NARROW_LEDGE &&
          text_has(response, "Thank you very much for the priceless zorkmid") &&
          text_has(response, "a door appears on the west end of the ledge")) ||
         (banker_escort(1, turn_room, after) &&
          text_has(response, "The gnome carefully places") && text_has(response, "in the deposit box"))))
        return AUDIO_CUE_GNOME;
    if (turn_room == ZORK2_DUSTY_ROOM && text_has(response, "The string starts to burn.") &&
        zork2_fuse_burning())
        return AUDIO_CUE_FUSE;
    return AUDIO_CUE_NONE;
}

// The place mat, the balloon's fire and the aquarium.
static AudioCue late_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if (text_has(response, "rusty iron key falls from it")) return AUDIO_CUE_MAT;
    if (text_has(response, "cloth bag inflates as it fills with hot air"))
        return AUDIO_CUE_IGNITION;
    if (turn_room == ZORK2_AQUARIUM_ROOM &&
        z_parent(ZORK2_DEAD_SERPENT) == ZORK2_AQUARIUM_ROOM && text_has(response, "shatters the glass"))
        return AUDIO_CUE_GLASS;
    return AUDIO_CUE_NONE;
}

static bool zork2_cue(CuePhase phase, const SoundTurn *turn, AudioCue *cue) {
    switch (phase) {
    case CUE_OPENING: *cue = opening_cue(turn); break;
    case CUE_EVENTS: *cue = event_cue(turn); break;
    case CUE_LATE: *cue = late_cue(turn); break;
    default: *cue = AUDIO_CUE_NONE; break;
    }
    return *cue != AUDIO_CUE_NONE;
}

static AudioCue zork2_book(const SoundTurn *turn, unsigned *note) {
    if (text_has(turn->response, "details the use of various magical objects")) {
        *note = ZORK2_NOTE_WHITE_BOOK_READ;
        return AUDIO_CUE_COLORED_BOOK;
    }
    if (!text_has(turn->response, "This book is written in a tongue with which I am unfamiliar"))
        return AUDIO_CUE_NONE;
    if (text_has(turn->response, "filled with purple prose")) *note = ZORK2_NOTE_PURPLE_BOOK_READ;
    else if (text_has(turn->command, "blue")) *note = ZORK2_NOTE_BLUE_BOOK_READ;
    else if (text_has(turn->command, "green")) *note = ZORK2_NOTE_GREEN_BOOK_READ;
    else {
        bool green = false, blue = false;
        for (unsigned i = 0; i < turn->nearby->count; i++) {
            green |= turn->nearby->id[i] == ZORK2_GREEN_BOOK;
            blue |= turn->nearby->id[i] == ZORK2_BLUE_BOOK;
        }
        green |= z_parent(ZORK2_GREEN_BOOK) == chapters[1].player;
        blue |= z_parent(ZORK2_BLUE_BOOK) == chapters[1].player;
        if (green == blue) return AUDIO_CUE_NONE;
        *note = blue ? ZORK2_NOTE_BLUE_BOOK_READ : ZORK2_NOTE_GREEN_BOOK_READ;
    }
    return AUDIO_CUE_COLORED_BOOK;
}

static AudioCue zork2_pickup(unsigned id, const SoundTurn *turn) {
    (void)turn;
    switch (id) {
    case ZORK2_RUBY_SPHERE: case ZORK2_DIAMOND_SPHERE: case ZORK2_SAPPHIRE_SPHERE: return AUDIO_CUE_GEM;
    case ZORK2_ZORKMID_COIN: return AUDIO_CUE_COINS;
    case ZORK2_VIOLIN: return AUDIO_CUE_VIOLIN;
    case ZORK2_TEAPOT: return AUDIO_CUE_CONTAINER;
    default: return AUDIO_CUE_NONE;
    }
}

const StorySounds zork2_sounds = {zork2_before_turn, zork2_cue, zork2_book, zork2_pickup};
