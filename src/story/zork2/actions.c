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
    return count;
}

static const Action robot[] = {
    DIRECTION("Go toward...", "robot, go"), SENTENCE("Lift cage", "robot, lift cage"),
    SENTENCE("Push round button", "robot, push round button"),
    SENTENCE("Push square button", "robot, push square button"),
    SENTENCE("Push triangle button", "robot, push triangular button")
};

static const Action demon[] = {
    {"Give me...", "demon, give me", NULL, PICK_TARGET},
    {"Move...", "demon, move", NULL, PICK_TARGET},
    {"Take...", "demon, take", NULL, PICK_TARGET},
    {"Attack...", "demon, attack", NULL, PICK_TARGET}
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
        for (unsigned i = 2; i < sizeof(robot) / sizeof(robot[0]); i++) list[count++] = robot[i];
    }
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
