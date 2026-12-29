#include "../actions.h"
#include "ids.h"

// Zork II's additions to the action menus, the robot's orders, and its scoped
// refusals.

static bool zork2_refusal(unsigned id, const char *verb, const char *reply) {
    if (id == ZORK2_WAND && verb && text_equal(verb, "wave") &&
        (text_has(reply, "At what?") ||
         text_has(reply, "A magic wand takes a while to recharge after use!"))) return true;
    if ((id == ZORK2_BUCKET || id == ZORK2_BALLOON) && verb && text_equal(verb, "take") &&
        text_has(reply, "You're inside of it!")) return true;
    if (id == ZORK2_CERBERUS && text_has(reply, "The three-headed dog snaps at you viciously!")) return true;
    if (id == ZORK2_PRINCESS && text_has(reply, "She's in a trance!")) return true;
    if (id == ZORK2_UNICORN_154 && (text_has(reply, "Unicorn? What unicorn?") ||
                     text_has(reply, "The unicorn is way up at the north end of the garden.")))
        return true;
    // The initial in the portrait's name terminates first-sentence matching.
    if (id == ZORK2_BANK_PORTRAIT &&
        (text_has(reply, "Pushing the portrait of J. Pierpont Flathead has no effect.") ||
                     text_has(reply, "Pushing the portrait of J. Pierpont Flathead doesn't seem to work.") ||
                     text_has(reply, "Moving the portrait of J. Pierpont Flathead reveals nothing.") ||
                     text_has(reply, "The portrait of J. Pierpont Flathead makes no sound."))) return true;
    if (id == ZORK2_CURTAIN_OF_LIGHT && text_has(reply, "Your hand seems to go through it")) return true;
    if (id == ZORK2_SAFETY_DEPOSIT_BOX && text_has(reply, "The gnome clutches it possessively.")) return true;
    if (id == ZORK2_GNOME_OF_ZURICH && text_has(reply, "The gnome appears increasingly impatient.")) return true;
    if (id == ZORK2_VOLCANO_GNOME && text_has(reply, "The gnome appears increasingly nervous.")) return true;
    if (id == ZORK2_CANDY && verb) {
        // Eating can implicitly pick up the candy before the refusal.
        if (text_equal(verb, "open") &&
            text_has(reply, "Such rich food would probably not be good for you")) return true;
        if (text_equal(verb, "eat") && z_parent(id) == chapters[1].player &&
            text_has(reply, "Such rich food would probably not be good for you")) return true;
        if (text_equal(verb, "drink") && (text_has(reply, "How can you drink that?") ||
                                         text_has(reply, "You're not holding that."))) return true;
    }
    return false;
}

static bool zork2_cake(unsigned id) {
    return id == ZORK2_GREEN_CAKE || id == ZORK2_BLUE_CAKE || id == ZORK2_ORANGE_CAKE || id == ZORK2_RED_CAKE;
}

static bool zork2_sphere(unsigned id) {
    return id == ZORK2_RUBY_SPHERE || id == ZORK2_DIAMOND_SPHERE || id == ZORK2_SAPPHIRE_SPHERE ||
           id == ZORK2_OBSIDIAN_SPHERE;
}

// Puzzle actions that would otherwise wait under More actions. Those that ask
// for a second object show only where the puzzle is, and those that put,
// pour, throw, wave or spray only while the player holds the thing; the rest
// are probed.
static unsigned zork2_puzzle_actions(unsigned id, Action list[MAX_ACTIONS], unsigned count) {
    unsigned room = z_global(Z_GLOBAL_LOCATION);
    bool held = z_parent(id) == chapters[1].player;
    if (id == ZORK2_PRINCESS) STORY_ADD(OBJECT("Kiss", "kiss"));
    if (id == ZORK2_LIZARD) STORY_ADD(OFFER("Give item...", "give", "to"));
    if (id == ZORK2_NEWSPAPER || id == ZORK2_BLACK_STRING) STORY_ADD(TARGET("Burn with...", "burn", "with"));
    if (id == ZORK2_NORTH_WALL_50 || id == ZORK2_SOUTH_WALL_199 || id == ZORK2_EAST_WALL_145 ||
        id == ZORK2_WEST_WALL_211)
        STORY_ADD(OBJECT("Walk through", "walk through"));
    // The balloon's wire ties to the hooks at the volcano's two ledges.
    if (id == ZORK2_BRAIDED_WIRE) {
        if (room == ZORK2_NARROW_LEDGE || room == ZORK2_WIDE_LEDGE) STORY_ADD(TARGET("Tie to...", "tie", "to"));
        STORY_ADD(OBJECT("Untie", "untie"));
    }
    if (id == ZORK2_BALLOON && z_parent(chapters[1].player) == id) STORY_ADD(SENTENCE("Land", "land"));
    // The oak door's lock on this side. The story turns the rusty key in it
    // and unlocks the keyhole only in other words; zork2_command_alias sends them.
    unsigned keyhole = room == ZORK2_TINY_ROOM ? ZORK2_KEYHOLE_130 : room == ZORK2_DREARY_ROOM ? ZORK2_KEYHOLE_108 : 0;
    if (keyhole && id == ZORK2_RUSTY_IRON_KEY && z_parent(id) == keyhole)
        STORY_ADD(SENTENCE("Turn", "turn key"));
    if (keyhole && id == keyhole && !z_global(ZORK2_OAK_DOOR_UNLOCKED) && !z_attr(ZORK2_OAK_DOOR, ATTR_OPEN))
        STORY_ADD(TARGET("Unlock with...", "unlock", "with"));
    if (((id == ZORK2_OAK_DOOR && !z_global(ZORK2_OAK_DOOR_UNLOCKED)) || id == ZORK2_COBWEB_DOOR) &&
        !z_attr(id, ATTR_OPEN))
        STORY_ADD(TARGET("Unlock with...", "unlock", "with"));
    // Water is held in the teapot or another vessel. The teapot pours it too,
    // in the water's words, since the story pours only the water itself.
    if (id == ZORK2_WATER_186 && (held || z_parent(z_parent(id)) == chapters[1].player))
        STORY_ADD(TARGET("Pour in...", "pour", "in"));
    if (id == ZORK2_TEAPOT && held && z_parent(ZORK2_WATER_186) == id)
        STORY_ADD(((Action){"Pour in...", "pour water in", NULL, PICK_TARGET}));
    // The flask's glass magnifies the tiny icing on the other cakes; the green
    // cake's "Eat Me" reads without it. The flask itself can be held up to
    // anything in view.
    if (z_parent(ZORK2_FLASK) == chapters[1].player) {
        if (zork2_cake(id) && id != ZORK2_GREEN_CAKE) STORY_ADD(TARGET("Read through...", "read", "through"));
        if (id == ZORK2_FLASK) STORY_ADD(OFFER("Read through...", "read", "through"));
    }
    if (!held) return count;
    if (id == ZORK2_WAND) STORY_ADD(TARGET("Wave at...", "wave", "at"));
    if (id == ZORK2_GRUE_REPELLENT) STORY_ADD(SELF("Spray on...", "spray", "on"));
    if (id == ZORK2_PLACE_MAT && room == ZORK2_TINY_ROOM) STORY_ADD(TARGET("Put under...", "put", "under"));
    if (id == ZORK2_DOG_COLLAR && room == ZORK2_CERBERUS_ROOM) STORY_ADD(TARGET("Put on...", "put", "on"));
    if (zork2_cake(id) && room == ZORK2_POOL_ROOM) STORY_ADD(TARGET("Throw in...", "throw", "in"));
    if (zork2_sphere(id) && room == ZORK2_WORKROOM) STORY_ADD(TARGET("Put on...", "put", "on"));
    if (id == ZORK2_SWORD && room == ZORK2_AQUARIUM_ROOM) STORY_ADD(TARGET("Throw at...", "throw", "at"));
    return count;
}

static unsigned zork2_menu(unsigned id, const char *name, StoryActionSlot slot, Action list[MAX_ACTIONS],
                           unsigned count) {
    if (slot == STORY_ACTIONS_EARLY && (text_equal(name, "robot") || text_equal(name, "demon")))
        STORY_ADD(MENU("Give orders...", SHOW_ORDERS));
    if (slot == STORY_ACTIONS_EARLY && id == ZORK2_BUCKET) {
        if (z_parent(chapters[1].player) == id) STORY_ADD(SENTENCE("Stand up", "stand"));
        else STORY_ADD(OBJECT("Enter", "enter"));
    }
    if (slot == STORY_ACTIONS_EARLY && id == ZORK2_TEAPOT) STORY_ADD(OBJECT("Fill", "fill"));
    if (slot == STORY_ACTIONS_LATE && id == ZORK2_DRAGON) STORY_ADD(OBJECT("Kick", "kick"));
    if (slot == STORY_ACTIONS_LATE) count = zork2_puzzle_actions(id, list, count);
    return count;
}

// Drop, Put in and Throw at, which need something in the robot's hands.
enum { ROBOT_HELD_FIRST = 6, ROBOT_HELD_LAST = 8 };
static const Action robot[] = {
    DIRECTION("Go toward...", "robot, go"), SENTENCE("Lift cage", "robot, lift cage"),
    SENTENCE("Push round button", "robot, push round button"),
    SENTENCE("Push square button", "robot, push square button"),
    SENTENCE("Push triangle button", "robot, push triangular button"),
    {"Take...", "robot, take", NULL, PICK_TARGET}, {"Drop...", "robot, drop", NULL, PICK_TARGET},
    {"Put in...", "robot, put", "in", PICK_TARGET}, {"Throw at...", "robot, throw", "at", PICK_SELF},
    {"Read...", "robot, read", NULL, PICK_TARGET}, {"Eat...", "robot, eat", NULL, PICK_TARGET},
    SENTENCE("Follow me", "robot, follow me")
};

static const Action demon[] = {
    {"Give me...", "demon, give me", NULL, PICK_TARGET},
    {"Move...", "demon, move", NULL, PICK_TARGET},
    {"Take...", "demon, take", NULL, PICK_TARGET},
    {"Attack...", "demon, attack", NULL, PICK_TARGET}, {"Find...", "demon, find", NULL, PICK_TARGET},
    {"Describe...", "demon, describe", NULL, PICK_TARGET}
};

// The robot only lifts the cage from inside it, and only the Machine Room has buttons.
static unsigned zork2_orders(const char *name, Action list[MAX_ACTIONS]) {
    if (text_equal(name, "demon")) {
        for (unsigned i = 0; i < sizeof(demon) / sizeof(demon[0]); i++) list[i] = demon[i];
        return sizeof(demon) / sizeof(demon[0]);
    }
    if (!text_equal(name, "robot")) return 0;
    unsigned room = z_global(Z_GLOBAL_LOCATION), count = 0;
    if (room == ZORK2_GAS_CAGE) {
        list[count++] = robot[1];
        return count;
    }
    list[count++] = robot[0];
    if (room == ZORK2_MACHINE_ROOM) {
        for (unsigned i = 2; i < 5; i++) list[count++] = robot[i];
    }
    // Taking the red sphere drops the cage on the robot, as the story means it to.
    // Thrown at the player, a held thing is a fatal joke. The other orders get
    // its excuses.
    bool holding = z_child(ZORK2_ROBOT);
    for (unsigned i = 5; i < sizeof(robot) / sizeof(robot[0]); i++)
        if (holding || i < ROBOT_HELD_FIRST || i > ROBOT_HELD_LAST) list[count++] = robot[i];
    return count;
}

static bool zork2_probe_skipped(unsigned id, unsigned parent, uint32_t attributes, const char *verb) {
    // PLID-FCN uses Open/Raise/Move for opening and Close/Lower for closing.
    // Keep the canonical Open or Close command and its live state check.
    if (((id == ZORK2_METAL_LID_112 && parent == ZORK2_TINY_ROOM) ||
         (id == ZORK2_METAL_LID_109 && parent == ZORK2_DREARY_ROOM)) &&
        (text_equal(verb, "pull") || text_equal(verb, "lift") ||
         text_equal(verb, "move") || text_equal(verb, "lower"))) return true;
    // In Zork II the Gazebo table has no action handler or TAKEBIT.
    // ITAKE picks a random refusal for it, which can resemble a successful reply.
    if (id == ZORK2_TABLE_178 && parent == ZORK2_GAZEBO_16 &&
        z_global(Z_GLOBAL_LOCATION) == ZORK2_GAZEBO_16 &&
        !(attributes & (1u << ATTR_PORTABLE)) && text_equal(verb, "take")) return true;
    return false;
}

static const NounAlias zork2_nouns[] = {
    {"quantity of salty water", "salty water"}, {"china teapot", "teapot"}, {"wooden bucket", "bucket"},
    {"pool of tears", "pool"}, {"Wizard's magic wand", "wand"}, {"Wizard of Frobozz", "wizard"},
    {"enormous menhir", "menhir"},
    {"cake frosted with green letters", "green cake"}, {"cake frosted with blue letters", "blue cake"},
    {"cake frosted with orange letters", "orange cake"}, {"cake frosted with red letters", "red cake"},
    {"stoppered glass flask filled with liquid", "flask"},
    // The story has no word for the debris, and would take "an" as one. Naming it leaves it out of Nearby.
    {"debris from an explosion", "debris"},
    {"red crystal sphere", "red sphere"}, {"blue crystal sphere", "blue sphere"},
    {"clear crystal sphere", "clear sphere"}, {"black crystal sphere", "black sphere"},
    {"door made of oak", "door"}, {"door partly covered in cobwebs", "door"},
    {"golden dragon statuette", "statuette"}, {"portrait of J. Pierpont Flathead", "portrait"},
    {"gigantic dog collar", "collar"}, {"three-headed dog", "cerberus"},
    {"priceless zorkmid", "coin"}, {"huge red dragon", "dragon"}, {"Gnome of Zurich", "gnome"},
};

// The story calls the brass lantern just "lamp".
static const NounAlias zork2_titles[] = {{"lamp", "Brass lantern"}};

static const OwnReply zork2_own_replies[] = {
    {ZORK2_CLOTH_BAG, "take", NULL}, {ZORK2_RECEPTACLE, "take", NULL}, {ZORK2_BRAIDED_WIRE, "take", NULL},
    {ZORK2_DIAMOND_SHAPED_WINDOW, "take", NULL}, {ZORK2_WATER_5, "take", NULL}, {ZORK2_BOX, "take", NULL},
    {ZORK2_ROSES, "take", NULL}, {ZORK2_SERPENT, "take", NULL}, {ZORK2_NEWSPAPER, "take", NULL},
    {ZORK2_OBSIDIAN_STAND, "take", NULL}, {ZORK2_DIAMOND_STAND, "take", NULL}, {ZORK2_RUBY_STAND, "take", NULL},
    {ZORK2_SAPPHIRE_STAND, "take", NULL},
    {ZORK2_WATER_186, "enter", NULL},
    {ZORK2_BANK_BILLS, "eat", NULL},
    {ZORK2_BUCKET, "burn", "with"},
    {ZORK2_LIZARD, "unlock", "with"},
};

const StoryActions zork2_actions = {
    .own_replies = zork2_own_replies,
    .own_reply_count = sizeof(zork2_own_replies) / sizeof(*zork2_own_replies),
    .surface_attribute = ZORK2_ATTR_SURFACE,
    .nouns = zork2_nouns,
    .noun_count = sizeof(zork2_nouns) / sizeof(*zork2_nouns),
    .titles = zork2_titles,
    .title_count = sizeof(zork2_titles) / sizeof(*zork2_titles),
    .refusal = zork2_refusal,
    .actions = zork2_menu,
    .orders = zork2_orders,
    .probe_skipped = zork2_probe_skipped,
};
