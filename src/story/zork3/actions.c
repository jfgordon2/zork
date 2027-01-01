#include "../actions.h"
#include "ids.h"
#include "rules.h"

// Zork III's additions to the action menus (the time machine, the sundial,
// the dungeon door) and its scoped refusals.

static bool zork3_refusal(unsigned id, const char *verb, const char *reply) {
    if (verb && (text_equal(verb, "pull") || text_equal(verb, "move")) &&
        text_has(reply, "You might be able to move the machine by pushing it.")) return true;
    if (id == ZORK3_DUNGEON_MASTER_11 && (text_has(reply, "The dungeon master isn't here.") ||
                     text_has(reply, "He is not here."))) return true;
    if (id == ZORK3_LADDER && text_has(reply, "Come, come!")) return true;
    if (id == ZORK3_CLIFF_220 && text_has(reply, "The cliff is above you!")) return true;
    if (id == ZORK3_MIRROR && text_has(reply, "You don't see a way to open the mirror here.")) return true;
    if (id == ZORK3_PANEL_29 && text_has(reply, "You don't see a way to open the panel here.")) return true;
    if ((id == ZORK3_GREY_MACHINE || id == ZORK3_BLACK_MACHINE) &&
        (text_has(reply, "It's massive and cannot even be moved.") ||
                                   text_has(reply, "It's too heavy to be pushed."))) return true;
    if (id == 2 && text_has(reply, "The pole cannot be lowered further.")) return true;
    if (id == ZORK3_COMPASS_ROSE && text_has(reply, "You could not possibly turn it or move it.")) return true;
    if (id == ZORK3_SWORD_ROCK && text_has(reply, "The stone is far too massive to be moved.")) return true;
    // The grotto formation is fixed scenery. TAKE returns a fragment
    // of a refusal and leaves it where it is.
    if (id == ZORK3_ROCK_STRUCTURE && verb && text_equal(verb, "take")) return true;
    // These two replies are refusals for Move/Press on the Royal Puzzle walls,
    // but Push uses a different reply and the same text can be a real outcome
    // elsewhere. Keep both the target and the verb in the scope.
    if (id < 257 || id > 260 || !verb) return false;
    if (!text_equal(verb, "move") && !text_equal(verb, "press")) return false;
    return text_has(reply, "the wall doesn't budge") || text_has(reply, "kckhfb");
}

static bool is_time_machine_seat(unsigned id) {
    return (id == ZORK3_MACHINE_SEAT || id == ZORK3_SEAT_121) && z_parent(id) == ZORK3_GOLD_MACHINE;
}

static unsigned zork3_early_actions(unsigned id, const char *name, Action list[MAX_ACTIONS], unsigned count) {
    bool aboard = z_parent(chapters[2].player) == ZORK3_GOLD_MACHINE;
    if (text_equal(name, "dungeon master")) STORY_ADD(MENU("Give orders...", SHOW_ORDERS));
    if (id == ZORK3_SUNDIAL) STORY_ADD(NUMBER("Turn dial...", "turn dial to", PICK_DIGIT));
    if (id == ZORK3_SHINY_OBJECT) STORY_ADD(OBJECT("Take", "take"));
    if (id == ZORK3_DIAL) STORY_ADD(NUMBER("Set dial...", "set dial to", PICK_YEAR));
    // The machine is pushed from outside it, along the room's exits.
    if (id == ZORK3_GOLD_MACHINE) {
        if (aboard) STORY_ADD(OBJECT("Get out", "get out of"));
        else {
            STORY_ADD(OBJECT("Enter", "enter"));
            STORY_ADD(DIRECTION("Push toward...", "push"));
        }
    }
    // The seat is a visible focus target in the time machine rooms. The story
    // accepts GET IN SEAT and places the player inside the machine, so expose
    // that route directly when the seat is focused. While seated, the machine
    // itself remains the exit target and offers GET OUT OF GOLD MACHINE.
    if (text_equal(name, "seat") && z_parent(id) == ZORK3_GOLD_MACHINE && !aboard)
        STORY_ADD(OBJECT("Enter", "get in"));
    if (is_time_machine_seat(id)) STORY_ADD(OBJECT("Look under", "look under"));
    return count;
}

// Puzzle actions that would otherwise wait under More actions. Those that ask
// for a second object show only where the puzzle is, and those that put or
// spray only while the player holds the thing; the rest are probed.
static unsigned zork3_puzzle_actions(unsigned id, unsigned room, Action list[MAX_ACTIONS], unsigned count) {
    // A whole sentence, because the shared Touch probe is kept to light sources.
    if (id == ZORK3_VIEWING_TABLE) STORY_ADD(SENTENCE("Touch", "touch table"));
    bool held = z_parent(id) == chapters[2].player;
    if (id == ZORK3_GRUE_REPELLENT && held) STORY_ADD(SELF("Spray on...", "spray", "on"));
    if (id == ZORK3_ROPE_137 && room == ZORK3_CLIFF_LEDGE) STORY_ADD(TARGET("Tie to...", "tie", "to"));
    if (id == ZORK3_RED_BEAM_OF_LIGHT) STORY_ADD(TARGET("Break with...", "break", "with"));
    if (id == ZORK3_GOLDEN_RING && held && z_parent(ZORK3_GOLD_MACHINE) == room)
        STORY_ADD(TARGET("Put under...", "put", "under"));
    if ((id == ZORK3_CLIFF_220 && room == ZORK3_CLIFF_TOP) || (id == ZORK3_LEDGE && room == ZORK3_CLIFF_LEDGE))
        STORY_ADD(OFFER("Throw over...", "throw", "over"));
    if (id == ZORK3_BRONZE_DOOR && !z_attr(id, ATTR_OPEN)) STORY_ADD(TARGET("Unlock with...", "unlock", "with"));
    return count;
}

static unsigned zork3_menu(unsigned id, const char *name, StoryActionSlot slot, Action list[MAX_ACTIONS],
                           unsigned count) {
    unsigned room = z_global(Z_GLOBAL_LOCATION);
    switch (slot) {
        case STORY_ACTIONS_EARLY: return zork3_early_actions(id, name, list, count);
        case STORY_ACTIONS_DOOR:
            if (id == ZORK3_DUNGEON_DOOR && room == ZORK3_DUNGEON_ENTRANCE) STORY_ADD(OBJECT("Knock on", "knock on"));
            return count;
        case STORY_ACTIONS_LATE:
            if (id == ZORK3_VIAL) STORY_ADD(OBJECT("Drink from", "drink from"));
            if (id == ZORK3_VIKING_SHIP) STORY_ADD(SENTENCE("Hail sailor", "hello sailor"));
            if (text_equal(name, "pedestal") && (room == ZORK3_JEWEL_PRESENT || room == ZORK3_JEWEL_947))
                STORY_ADD(SENTENCE("Read plaque", "read plaque"));
            if (id == ZORK3_OLD_MAN) STORY_ADD(SENTENCE("Wake", "wake man"));
            if (id == ZORK3_HOODED_FIGURE && zork3_figure_defenseless() && z_parent(ZORK3_HOOD) == id)
                STORY_ADD(SENTENCE("Remove hood", "take hood"));
            if (id == ZORK3_SHORT_POLE || id == ZORK3_LONG_POLE) {
                STORY_ADD(OBJECT("Lift", "lift"));
                STORY_ADD(OBJECT("Lower", "lower"));
            }
            return zork3_puzzle_actions(id, room, list, count);
    }
    return count;
}

static const Action master[] = {
    DIRECTION("Go toward...", "master, go"), SENTENCE("Follow me", "master, follow me"),
    SENTENCE("Stay here", "master, stay"),
    SENTENCE("Open door", "master, open door"), SENTENCE("Close door", "master, close door"),
    SENTENCE("Push button", "master, push button"),
    {"Turn dial...", "master, turn dial to", NULL, PICK_DIGIT},
    SENTENCE("Go to parapet", "master, go to parapet"), {"Take...", "master, take", NULL, PICK_TARGET}
};

static unsigned zork3_orders(const char *name, Action list[MAX_ACTIONS]) {
    if (!text_equal(name, "dungeon master")) return 0;
    for (unsigned i = 0; i < sizeof(master) / sizeof(master[0]); i++) list[i] = master[i];
    return sizeof(master) / sizeof(master[0]);
}

// TM-SEAT-F sends these three forms through the same branch as Look under,
// including when it retrieves the concealed ring.
static bool zork3_probe_skipped(unsigned id, unsigned parent, uint32_t attributes, const char *verb) {
    (void)parent;
    (void)attributes;
    return is_time_machine_seat(id) &&
           (text_equal(verb, "pull") || text_equal(verb, "lift") || text_equal(verb, "move"));
}

static const NounAlias zork3_nouns[] = {
    {"shiny object", "object"}, {"very ancient book", "book"}, {"heavy but invisible liquid", "potion"},
    {"Guardians of Zork", "guardians"}, {"rock structure", "crystal"},
};

// The story calls the brass lantern just "lamp".
static const NounAlias zork3_titles[] = {{"lamp", "Brass lantern"}};

static const char *const zork3_no_effect[] = {
    "the stairs are endless", "the exit is too far above your head", "you can't grab the wall to pull it", NULL
};
static const char *const zork3_blocks_climb[] = {"the stairs are endless", NULL};

static const OwnReply zork3_own_replies[] = {
    {ZORK3_PLAQUE, "take", NULL}, {ZORK3_RED_BEAM_OF_LIGHT, "take", NULL}, {ZORK3_DUNGEON_MASTER_1, "take", NULL},
    {ZORK3_MANHOLE_COVER, "take", NULL},
    {ZORK3_TREE, "burn", "with"}, {ZORK3_ROPE_47, "burn", "with"},
    {ZORK3_CHEST, "tie", "to"},
    {ZORK3_STEEL_DOOR, "close", NULL},
};

// The Royal Puzzle's ladder leads out only from the square under the opening,
// with the block that carries it alongside. Both are hidden from the profile.
static bool zork3_vertical_exits(unsigned room, uint8_t *directions) {
    enum { UNDER_OPENING = 1, BESIDE_OPENING = 2, LADDER_BLOCK = 0xFFFE };
    if (room != ZORK3_ROYAL_PUZZLE_ROOM) return false;
    const uint8_t *beside = z_dynamic() + z_global(ZORK3_PUZZLE_BLOCKS) + 2 * BESIDE_OPENING;
    bool out = z_global(ZORK3_PUZZLE_SQUARE) == UNDER_OPENING && (beside[0] << 8 | beside[1]) == LADDER_BLOCK;
    *directions = out ? VERTICAL_ROUTE_UP : 0;
    return true;
}

static const KeptStairs zork3_kept_stairs[] = {
    {ZORK3_AQUEDUCT_VIEW, "down"}, // The drop would be fatal.
    {ZORK3_ENDLESS_STAIR, "up"},   // The stairs are endless.
};

const StoryActions zork3_actions = {
    .vertical_exits = zork3_vertical_exits,
    .kept_stairs = zork3_kept_stairs,
    .kept_stair_count = sizeof(zork3_kept_stairs) / sizeof(*zork3_kept_stairs),
    .own_replies = zork3_own_replies,
    .own_reply_count = sizeof(zork3_own_replies) / sizeof(*zork3_own_replies),
    .surface_attribute = ZORK3_ATTR_SURFACE,
    .orders = zork3_orders,
    .no_effect = zork3_no_effect,
    .blocks_climb = zork3_blocks_climb,
    .nouns = zork3_nouns,
    .noun_count = sizeof(zork3_nouns) / sizeof(*zork3_nouns),
    .titles = zork3_titles,
    .title_count = sizeof(zork3_titles) / sizeof(*zork3_titles),
    .refusal = zork3_refusal,
    .actions = zork3_menu,
    .probe_skipped = zork3_probe_skipped,
};
