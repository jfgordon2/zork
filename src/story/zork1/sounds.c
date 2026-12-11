#include "rules.h"
#include "../sounds.h"
#include "../../chapter.h"
#include "../../travel_rules.h"
#include "../../visual_state.h"
#include "../../zmachine.h"

// Zork I's sound effects: the cues its story events and objects play, which
// trilogy.c asks for at fixed points among the generic cues (story/sounds.h).

static bool grate_unlocked_before, dome_rope_tied_before;

static void zork1_before_turn(unsigned room) {
    if (room == ZORK1_GRATING_ROOM) grate_unlocked_before = z_global(ZORK1_GRATE_UNLOCKED) != 0;
    if (room == ZORK1_DOME_ROOM) dome_rope_tied_before = z_global(ZORK1_DOME_ROPE_TIED) != 0;
}

// The end of the game.
static AudioCue opening_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if (zork1_barrow_finished() && text_has(response, "mastered the first part")) return AUDIO_CUE_VICTORY;
    return AUDIO_CUE_NONE;
}

// Fights, the thief, and the machinery and magic of the Great Underground Empire.
static AudioCue event_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if (turn_room == ZORK1_TROLL_ROOM && after == ZORK1_TROLL_ROOM) {
        if (!z_parent(ZORK1_TROLL) && text_has(response, "the troll breathes his last breath"))
            return AUDIO_CUE_TROLL_DEFEAT;
        if (text_has(response, "troll is staggered") || text_has(response, "knocks out the troll"))
            return AUDIO_CUE_TROLL_HIT;
    }
    if (turn_room != ZORK1_TROLL_ROOM && after == ZORK1_TROLL_ROOM &&
        !visited_has(turn->visited, ZORK1_TROLL_ROOM) &&
        text_has(response, "brandishing a bloody axe, blocks all passages"))
        return AUDIO_CUE_TROLL_ARRIVAL;
    if (turn_room != ZORK1_CYCLOPS_ROOM && after == ZORK1_CYCLOPS_ROOM &&
        !visited_has(turn->visited, ZORK1_CYCLOPS_ROOM) &&
        z_parent(ZORK1_CYCLOPS) == after && text_has(response, "blocks the staircase"))
        return AUDIO_CUE_CYCLOPS_ARRIVAL;
    if (!z_parent(ZORK1_THIEF) && text_has(response, "the thief breathes his last breath"))
        return AUDIO_CUE_THIEF_DEFEAT;
    if (turn_room == after && z_parent(ZORK1_THIEF) == after &&
        (text_has(response, "The thief is staggered") ||
         text_has(response, "The thief is struck on the arm") ||
         text_has(response, "knocks out the thief")))
        return AUDIO_CUE_THIEF_HIT;
    if (z_parent(ZORK1_THIEF) == after &&
        (text_has(response, "The thief stabs a deep cut in your upper arm") ||
         text_has(response, "The stiletto touches your forehead, and the blood obscures your vision")))
        return AUDIO_CUE_THIEF_INJURY;
    if ((text_has(response, "Someone carrying a large bag is casually leaning") ||
         text_has(response, "quietly abstracted some valuables") ||
         text_has(response, "robbed you blind first") ||
         text_has(response, "appropriated the valuables in the room")))
        return AUDIO_CUE_THIEF_ARRIVAL;
    if (text_has(response, "the rainbow appears to become solid"))
        return AUDIO_CUE_RAINBOW;
    if (turn_room == ZORK1_DOME_ROOM && after == ZORK1_DOME_ROOM &&
        !dome_rope_tied_before && z_global(ZORK1_DOME_ROPE_TIED) &&
        text_has(response, "The rope drops over the side and comes within ten feet of the floor."))
        return AUDIO_CUE_ROPE;
    if (turn_room == ZORK1_MACHINE_ROOM && after == ZORK1_MACHINE_ROOM &&
        text_has(response, "The machine comes to life (figuratively)"))
        return AUDIO_CUE_DIAMOND_MACHINE;
    if (turn_room == ZORK1_SHAFT_ROOM && after == ZORK1_SHAFT_ROOM &&
        (text_has(response, "The basket is lowered to the bottom of the shaft.") ||
         text_has(response, "The basket is raised to the top of the shaft.")))
        return AUDIO_CUE_MINE_BASKET;
    if (turn_room == ZORK1_DAM && after == ZORK1_DAM &&
        ((z_global(ZORK1_SLUICES_OPEN) && text_has(response, "sluice gates open and water pours")) ||
         (!z_global(ZORK1_SLUICES_OPEN) && text_has(response, "sluice gates close and water starts to collect"))))
        return AUDIO_CUE_DAM;
    if (turn_room == ZORK1_MAINTENANCE_ROOM &&
        text_has(response, "a stream of water appears to burst from the east wall"))
        return AUDIO_CUE_LEAK;
    if (turn_room == ZORK1_DAM_BASE && after == ZORK1_FRIGID_RIVER_37 &&
        z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT)
        return AUDIO_CUE_LAKE;
    if (turn_room == ZORK1_HADES_GATE &&
        text_has(response, "the spirits, sensing a greater power, flee through the walls"))
        return AUDIO_CUE_BANISH;
    if (turn_room == ZORK1_HADES_GATE && after == ZORK1_HADES_GATE &&
        z_parent(ZORK1_HOT_BELL) == ZORK1_HADES_GATE &&
        text_has(response, "The bell suddenly becomes red hot and falls to the ground"))
        return AUDIO_CUE_HADES_BELL;
    if (turn_room == ZORK1_HADES_GATE && text_has(response, "The candles are lit.") &&
        text_has(response, "The spirits cower"))
        return AUDIO_CUE_CANDLES;
    if (turn_room == ZORK1_GRATING_ROOM && after == ZORK1_GRATING_ROOM) {
        // GRUNLOCK is separate from the grating's OPEN attribute.
        bool unlocked = z_global(ZORK1_GRATE_UNLOCKED) != 0;
        if (unlocked != grate_unlocked_before) {
            if (unlocked && text_has(response, "The grate is unlocked.")) return AUDIO_CUE_LATCH;
            if (!unlocked && text_has(response, "The grate is locked.")) return AUDIO_CUE_LOCK;
        }
    }
    return AUDIO_CUE_NONE;
}

// The Loud Room, the cyclops leaving or sleeping, and the bat.
static AudioCue late_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if (turn_room == ZORK1_LOUD_ROOM && after == ZORK1_LOUD_ROOM &&
        z_global(ZORK1_LOUD_ROOM_QUIET) && text_has(response, "The acoustics of the room change subtly."))
        return AUDIO_CUE_ECHO;
    if (turn_room == ZORK1_CYCLOPS_ROOM) {
        if (z_global(ZORK1_CYCLOPS_FLED) && text_has(response, "flees the room by knocking down the wall"))
            return AUDIO_CUE_CYCLOPS_FLEE;
        if (text_has(response, "falls fast asleep")) return AUDIO_CUE_CYCLOPS_SLEEP;
    }
    if (after != turn_room && text_has(response, "bat grabs you by the scruff"))
        return AUDIO_CUE_BAT;
    return AUDIO_CUE_NONE;
}

// The trap door and the mailbox have their own sounds when opened or closed.
static AudioCue latch_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if ((after == ZORK1_LIVING_ROOM || after == ZORK1_CELLAR) &&
        z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN) != sound_marked(turn, ZORK1_TRAP_DOOR))
        return AUDIO_CUE_TRAP_DOOR;
    if (after == ZORK1_WEST_OF_HOUSE && z_attr(ZORK1_MAILBOX, ATTR_OPEN) != sound_marked(turn, ZORK1_MAILBOX))
        return AUDIO_CUE_MAILBOX;
    return AUDIO_CUE_NONE;
}

// A carried treasure put in the trophy case for points.
static AudioCue carried_cue(const SoundTurn *turn) {
    SOUND_TURN(turn);
    if (turn_room == ZORK1_LIVING_ROOM && after == ZORK1_LIVING_ROOM &&
        z_global(Z_GLOBAL_SCORE) > zork1_trophy_score_before()) {
        for (unsigned id = z_child(ZORK1_TROPHY_CASE); id; id = z_sibling(id))
            if (sound_marked(turn, id)) return AUDIO_CUE_TROPHY;
    }
    return AUDIO_CUE_NONE;
}

static bool zork1_cue(CuePhase phase, const SoundTurn *turn, AudioCue *cue) {
    switch (phase) {
    case CUE_OPENING: *cue = opening_cue(turn); break;
    case CUE_EVENTS: *cue = event_cue(turn); break;
    case CUE_LATE: *cue = late_cue(turn); break;
    case CUE_LATCH: *cue = latch_cue(turn); break;
    case CUE_CARRIED: *cue = carried_cue(turn); break;
    default: *cue = AUDIO_CUE_NONE; break;
    }
    return *cue != AUDIO_CUE_NONE;
}

static AudioCue zork1_book(const SoundTurn *turn, unsigned *id) {
    if (!text_has(turn->response, "You are the privileged owner of ZORK I")) return AUDIO_CUE_NONE;
    *id = ZORK1_OWNERS_MANUAL;
    return AUDIO_CUE_MANUAL;
}

static AudioCue zork1_pickup(unsigned id, const SoundTurn *turn) {
    (void)turn;
    switch (id) {
    case ZORK1_BAG_OF_COINS: return AUDIO_CUE_COINS;
    case ZORK1_EGG: return AUDIO_CUE_EGG;
    case ZORK1_SCREWDRIVER: case ZORK1_WRENCH: return AUDIO_CUE_TOOL;
    case ZORK1_BOTTLE: return AUDIO_CUE_CONTAINER;
    default: return AUDIO_CUE_NONE;
    }
}

const StorySounds zork1_sounds = {zork1_before_turn, zork1_cue, zork1_book, zork1_pickup};
