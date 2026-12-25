#include "../actions.h"
#include "ids.h"

// Zork I's additions to the action menus and its scoped refusals.

static bool zork1_refusal(unsigned id, const char *verb, const char *reply) {
    if (verb && text_equal(verb, "climb") &&
        text_has(reply, "You can't get up there with what you're carrying.")) return true;
    if (id == ZORK1_MAGIC_BOAT && verb && text_equal(verb, "light") &&
        text_has(reply, "If you wish to burn the magic boat, you should say so.")) return true;
    // The house parser accepts OPEN as a synonym for ENTER at the window.
    if (id == ZORK1_WHITE_HOUSE && verb && text_equal(verb, "open") &&
        z_global(Z_GLOBAL_LOCATION) == ZORK1_BEHIND_HOUSE)
        return true;
    return false;
}

static unsigned zork1_menu(unsigned id, const char *name, StoryActionSlot slot, Action list[MAX_ACTIONS],
                           unsigned count) {
    (void)name;
    if (slot == STORY_ACTIONS_EARLY && (id == ZORK1_MAGIC_BOAT || id == ZORK1_PUNCTURED_BOAT)) {
        if (z_parent(chapters[0].player) == id) STORY_ADD(OBJECT("Get out", "get out of"));
        else STORY_ADD(OBJECT("Enter", "enter"));
    }
    if (slot != STORY_ACTIONS_LATE) return count;
    if (id == ZORK1_TRAP_DOOR) STORY_ADD(SENTENCE("Descend", "down"));
    if (id == ZORK1_RAINBOW_59) STORY_ADD(OBJECT("Cross", "cross"));
    if (id == ZORK1_PUNCTURED_BOAT) STORY_ADD(TARGET("Patch with...", "plug", "with"));
    if (id == ZORK1_PILE_OF_LEAVES) STORY_ADD(OBJECT("Move", "move"));
    if (id == ZORK1_GRATING) {
        if (z_attr(id, ATTR_OPEN)) {
            if (z_global(Z_GLOBAL_LOCATION) == ZORK1_GRATING_ROOM) STORY_ADD(SENTENCE("Climb up", "up"));
            else STORY_ADD(SENTENCE("Descend", "down"));
        } else STORY_ADD(TARGET("Unlock with...", "unlock", "with"));
    }
    if (id == ZORK1_TROLL) STORY_ADD(OFFER("Throw item...", "throw", "at"));
    if (id == ZORK1_CANDLES) STORY_ADD(TARGET("Light with...", "light", "with"));
    if (id == ZORK1_CARPET) {
        STORY_ADD(OBJECT("Look under", "look under"));
        STORY_ADD(OBJECT("Move", "move"));
    }
    // Puzzle actions that would otherwise wait under More actions. Touch is a
    // whole sentence because the shared Touch probe is kept to light sources.
    if (id == ZORK1_MIRROR_183 || id == ZORK1_MIRROR_234) STORY_ADD(SENTENCE("Touch", "touch mirror"));
    // Ahead of the Lift probe, which the sceptre answers the same way.
    if (id == ZORK1_SCEPTRE) STORY_ADD(OBJECT("Wave", "wave"));
    unsigned room = z_global(Z_GLOBAL_LOCATION);
    if (id == ZORK1_ROPE && room == ZORK1_DOME_ROOM && z_parent(id) == chapters[0].player &&
        !z_global(ZORK1_DOME_ROPE_TIED))
        STORY_ADD(TARGET("Tie to...", "tie", "to"));
    if (id == ZORK1_BOLT || id == ZORK1_SWITCH) STORY_ADD(TARGET("Turn with...", "turn", "with"));
    if (id == ZORK1_PILE_OF_PLASTIC) STORY_ADD(TARGET("Inflate with...", "inflate", "with"));
    if (id == ZORK1_SAND) STORY_ADD(TARGET("Dig with...", "dig", "with"));
    return count;
}

// The mine ladder and the stairs above the Gas Room have fixed directions, so
// the menu needn't ask the parser which way they climb.
static Action zork1_climb(unsigned id, unsigned room) {
    if (id == ZORK1_MINE_LADDER && room == ZORK1_LADDER_TOP)
        return (Action)OBJECT("Climb down", "climb down");
    if ((id == ZORK1_MINE_LADDER && room == ZORK1_LADDER_BOTTOM) ||
        (id == ZORK1_STAIRS && (room == ZORK1_LADDER_TOP || room == ZORK1_GAS_ROOM)))
        return (Action)OBJECT("Climb up", "climb up");
    return (Action){NULL, NULL, NULL, DO_OBJECT};
}

static const NounAlias zork1_nouns[] = {
    {"pair of candles", "candles"}, {"pile of plastic", "plastic"}, {"hand-held air pump", "pump"},
    {"red hot brass bell", "bell"}, {"jewel-encrusted egg", "egg"}, {"Entrance to Hades", "gate"},
    {"number of ghosts", "ghosts"},
};

static const char *const zork1_no_effect[] = {
    "can't see how to get in from here", "doesn't look like he'll let you past", "securely anchored",
    // The shaft basket and the barred trap door refuse a move they cannot make
    // now, and the lowered basket's chain end can only be raised.
    "too late for that", "is at the other end of the chain", NULL
};
static const char *const zork1_blocks_climb[] = {
    "only santa claus climbs down chimneys", "doesn't look like he'll let you past", NULL
};

static const OwnReply zork1_own_replies[] = {
    {ZORK1_PILE_OF_BODIES, "take", NULL}, {ZORK1_MIRROR_183, "take", NULL}, {ZORK1_MIRROR_234, "take", NULL},
    {ZORK1_MAILBOX, "take", NULL}, {ZORK1_BOARD, "take", NULL}, {ZORK1_CARPET, "take", NULL},
    {ZORK1_TROPHY_CASE, "take", NULL}, {ZORK1_CYCLOPS, "take", NULL}, {ZORK1_THIEF, "take", NULL},
    {ZORK1_TROLL, "take", NULL}, {ZORK1_LARGE_BAG, "take", NULL}, {ZORK1_MACHINE, "take", NULL},
    {ZORK1_BOLT, "take", NULL}, {ZORK1_GREEN_BUBBLE, "take", NULL}, {ZORK1_BAT, "take", NULL},
    {ZORK1_SHAFT_BASKET, "take", NULL}, {ZORK1_HOT_BELL, "take", NULL}, {ZORK1_WATER_6, "take", NULL},
    {ZORK1_YELLOW_BUTTON, "read", NULL}, {ZORK1_BROWN_BUTTON, "read", NULL}, {ZORK1_RED_BUTTON, "read", NULL},
    {ZORK1_BLUE_BUTTON, "read", NULL},
    {ZORK1_BLACK_BOOK, "close", NULL},
    {ZORK1_DAM_223, "open", NULL},
    {ZORK1_MAGIC_BOAT, "fill", NULL},
    {ZORK1_PILE_OF_BODIES, "burn", "with"}, {ZORK1_WHITE_HOUSE, "burn", "with"},
    {ZORK1_WOODEN_DOOR, "burn", "with"},
    {ZORK1_DAM_223, "plug", "with"},
};

static const KeptStairs zork1_kept_stairs[] = {
    {ZORK1_KITCHEN, "down"},    // Only Santa Claus climbs down chimneys.
    {ZORK1_CYCLOPS_ROOM, "up"}, // The cyclops won't let you past.
    {ZORK1_TORCH_ROOM, "up"},   // The rope is out of reach.
};

const StoryActions zork1_actions = {
    .kept_stairs = zork1_kept_stairs,
    .kept_stair_count = sizeof(zork1_kept_stairs) / sizeof(*zork1_kept_stairs),
    .own_replies = zork1_own_replies,
    .own_reply_count = sizeof(zork1_own_replies) / sizeof(*zork1_own_replies),
    .surface_attribute = ZORK1_ATTR_SURFACE,
    .no_effect = zork1_no_effect,
    .blocks_climb = zork1_blocks_climb,
    .nouns = zork1_nouns,
    .noun_count = sizeof(zork1_nouns) / sizeof(*zork1_nouns),
    .refusal = zork1_refusal,
    .actions = zork1_menu,
    .climb = zork1_climb,
};
