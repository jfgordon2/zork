#include "rules.h"
#include "../sounds.h"
#include "../../chapter.h"
#include "../../travel_rules.h"
#include "../../visual_state.h"
#include "../../zmachine.h"

// Zork III's sound effects: the cues its story events and objects play, which
// trilogy.c asks for at fixed points among the generic cues (story/sounds.h).

static bool cell_door_open_before;
static uint8_t parapet_dial_before;

static void zork3_before_turn(unsigned room) {
    if (room == ZORK3_PRISON_CELL) cell_door_open_before = z_attr(ZORK3_CELL_DOOR, ATTR_OPEN);
    if (room == ZORK3_PARAPET) parapet_dial_before = visual_state_parapet_dial();
}

// The end of the game, and waking at the Endless Stair after a death.
static AudioCue opening_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if (after == ZORK3_TREASURY && text_has(response, "Your potential is")) return AUDIO_CUE_VICTORY;
    if (after == ZORK3_ENDLESS_STAIR && text_has(response, "You have died") && text_has(response, "awakening"))
        return AUDIO_CUE_REVIVAL;
    return AUDIO_CUE_NONE;
}

// The engravings, the parapet, the prison, the lake and the mirror.
static AudioCue event_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if (turn_room == ZORK3_ENGRAVINGS_ROOM && after == ZORK3_ENGRAVINGS_ROOM &&
        text_has(response, "you now notice the bare outline of a secret door"))
        return AUDIO_CUE_SECRET;
    if (turn_room == ZORK3_PARAPET && after == ZORK3_PARAPET) {
        if (parapet_dial_before != visual_state_parapet_dial() && text_has(response, "The dial now points to "))
            return AUDIO_CUE_PARAPET_DIAL;
        if (text_has(response, "The button depresses with a slight click, and pops back."))
            return AUDIO_CUE_PARAPET_BUTTON;
    }
    if (turn_room == ZORK3_PRISON_CELL && after == ZORK3_PRISON_CELL &&
        z_attr(ZORK3_CELL_DOOR, ATTR_OPEN) != cell_door_open_before &&
        (text_has(response, "The cell door is now closed.") ||
         text_has(response, "The cell door is now open.")))
        return AUDIO_CUE_CELL_DOOR;
    if (turn_room == ZORK3_LAKE && after == ZORK3_UNDERWATER)
        return AUDIO_CUE_DIVE;
    if (turn_room == ZORK3_UNDERWATER && after == ZORK3_LAKE)
        return AUDIO_CUE_SURFACE;
    if (text_has(response, "The spray smells like a mixture of old socks and burning rubber."))
        return AUDIO_CUE_REPELLENT;
    if (turn_room == ZORK3_ROYAL_PUZZLE_ROOM && after == ZORK3_PUZZLE_ENTRANCE_ALT &&
        text_has(response, "With the help of the ladder, you exit the puzzle."))
        return AUDIO_CUE_PUZZLE_LADDER;
    if (!z_parent(ZORK3_INVISIBLE_LIQUID) && text_has(response, "the contents in one gulp"))
        return AUDIO_CUE_DRINK;
    if (turn_room == ZORK3_BEAM_ROOM && after == ZORK3_BEAM_ROOM &&
        text_has(response, "The beam is now interrupted"))
        return AUDIO_CUE_BEAM;
    if (turn_room == ZORK3_BUTTON_ROOM && after == ZORK3_BUTTON_ROOM &&
        zork3_mirror_panel_open() && text_has(response, "Click. Snap!"))
        return AUDIO_CUE_LATCH;
    if (turn_room == ZORK3_MIRROR_INTERIOR && after == ZORK3_MIRROR_INTERIOR &&
        (text_has(response, "The structure rotates clockwise") ||
         text_has(response, "The structure rotates counterclockwise")))
        return AUDIO_CUE_MIRROR;
    if (turn_room == ZORK3_PRISON_CELL_ALT &&
        text_has(response, "the massive bolt gives way"))
        return AUDIO_CUE_LATCH;
    return AUDIO_CUE_NONE;
}

// The lake shores, the cliff, time travel, the dungeon door, the hooded figure and the puzzle.
static AudioCue late_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if (after == ZORK3_LAKE &&
        (turn_room == ZORK3_LAKE_SHORE || turn_room == ZORK3_WEST_SHORE ||
         turn_room == ZORK3_SOUTH_SHORE))
        return AUDIO_CUE_LAKE;
    if (turn_room == ZORK3_WATER_SLIDE && after == ZORK3_DAMP_PASSAGE)
        return AUDIO_CUE_SLIDE;
    if (zork3_great_door_cleft_open() &&
        text_has(response, "The entire dungeon shakes violently"))
        return AUDIO_CUE_QUAKE;
    if (turn_room == ZORK3_CLIFF_LEDGE && after == ZORK3_CLIFF_LEDGE &&
        text_has(response, "the chest is lifted to the top of the cliff"))
        return AUDIO_CUE_CHEST;
    if (turn_room == ZORK3_CLIFF_LEDGE && after == ZORK3_CLIFF_LEDGE &&
        text_has(response, "A few small stones fall near your feet"))
        return AUDIO_CUE_ROCKFALL;
    if (after != turn_room &&
        text_has(response, "You experience a brief period of disorientation") &&
        text_has(response, "When your vision returns"))
        return AUDIO_CUE_TIME_TRAVEL;
    if (dungeon_admission(2, turn_room, after) &&
        text_has(response, "The knock reverberates along the hall") &&
        text_has(response, "I am the Master of the Dungeon"))
        return AUDIO_CUE_KNOCK;
    if (turn_room == ZORK3_LAND_OF_SHADOW_30 && after == ZORK3_LAND_OF_SHADOW_30) {
        if (text_has(response, "recoil in horror at the sight of your own face"))
            return AUDIO_CUE_HOOD_REVEAL;
        if (text_has(response, "hooded figure is hit with a quick slash") ||
            text_has(response, "hooded figure is badly wounded") ||
            text_has(response, "Blood trickles down the figure's arm") ||
            text_has(response, "hooded figure, fatally wounded, slumps"))
            return AUDIO_CUE_HOOD_HIT;
    }
    if (turn_room == ZORK3_ROYAL_PUZZLE_ROOM && text_has(response, "wall slides forward"))
        return AUDIO_CUE_WALL;
    return AUDIO_CUE_NONE;
}

static bool zork3_cue(CuePhase phase, const SoundTurn *turn, AudioCue *cue) {
    *cue = AUDIO_CUE_NONE;
    switch (phase) {
    case CUE_OPENING: *cue = opening_cue(turn); break;
    case CUE_EVENTS: *cue = event_cue(turn); break;
    case CUE_LATE: *cue = late_cue(turn); break;
    case CUE_LATCH:
        // Opening the engravings' secret door makes no latch sound.
        return turn->after == ZORK3_ENGRAVINGS_ROOM &&
               text_has(turn->response, "The massive stone door opens noiselessly");
    default: break;
    }
    return *cue != AUDIO_CUE_NONE;
}

static AudioCue zork3_book(const SoundTurn *turn, unsigned *id) {
    if (!text_has(turn->response, "The words seem to change colour as you read them")) return AUDIO_CUE_NONE;
    *id = ZORK3_ANCIENT_BOOK;
    return AUDIO_CUE_ANCIENT_BOOK;
}

static AudioCue zork3_pickup(unsigned id, const SoundTurn *turn) {
    unsigned room = turn->before;
    if (id == ZORK3_VIAL) return AUDIO_CUE_VIAL;
    if (id == ZORK3_CLOAK) return AUDIO_CUE_CLOTH;
    if ((room == ZORK3_JEWEL_947 || room == ZORK3_JEWEL_PAST || room == ZORK3_JEWEL_PRESENT) &&
        (id == ZORK3_GOLDEN_RING || id == ZORK3_KNIFE || id == ZORK3_SCEPTRE))
        return AUDIO_CUE_JEWEL;
    return AUDIO_CUE_NONE;
}

const StorySounds zork3_sounds = {zork3_before_turn, zork3_cue, zork3_book, zork3_pickup};
