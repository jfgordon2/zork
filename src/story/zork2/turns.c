#include "rules.h"
#include "ids.h"
#include "../next_steps.h"
#include "../../zmachine.h"
#include "../turn_events.h"
#include "../../chapter.h"
#include "../../text.h"

// What Zork II learns from the player's turns: the Wizard's spells, heard as he
// casts them, and the faraway treasures the demon can be asked to fetch.

const char *const zork2_spell_names[ZORK2_SPELL_COUNT] = {
    "fall", "float", "freeze", "fence", "fierce", "ferment", "fear",
    "feeble", "fumble", "filch", "fantasize", "fireproof"
};

void zork2_learn_spells(const char *response) {
    static const char *const introductions[] = {
        "The Wizard, in a deep and resonant voice, speaks the word \"",
        "The Wizard incants \"",
        "The Wizard snatches the wand away, muttering the word \""
    };
    uint16_t learned = zork2_wizard_spells();
    for (unsigned i = 0; i < sizeof(introductions) / sizeof(introductions[0]); i++) {
        const char *word = text_find(response, introductions[i]);
        if (!word) continue;
        while (*word != '"') word++;
        word++;
        char name[12];
        unsigned length = 0;
        while (word[length] && word[length] != '!' && word[length] != '"' && length + 1 < sizeof(name)) {
            name[length] = word[length];
            length++;
        }
        if (word[length] != '!' && word[length] != '"') continue;
        name[length] = 0;
        for (unsigned spell = 0; spell < ZORK2_SPELL_COUNT; spell++)
            if (text_equal(name, zork2_spell_names[spell])) learned |= 1u << spell;
    }
    zork2_set_wizard_spells(learned);
}

// The demon in the Pentagram Room can fetch things from rooms the player has
// seen in light (the saved exploration map records them).
unsigned zork2_distant_targets(unsigned room, unsigned object, const uint8_t visited[VISITED_BYTES], uint16_t ids[4]) {
    unsigned count = 0;
    if (room != ZORK2_PENTAGRAM_ROOM || object != ZORK2_DEMON) return 0;
    if (visited_has(visited, ZORK2_MENHIR_ROOM)) ids[count++] = ZORK2_MENHIR_166;
    if (visited_has(visited, ZORK2_CERBERUS_ROOM)) ids[count++] = ZORK2_CERBERUS_208;
    if (visited_has(visited, ZORK2_TROPHY_ROOM)) ids[count++] = ZORK2_TROPHY_CABINET_222;
    return count;
}

unsigned zork2_turn_events(unsigned before, unsigned after, const char *response) {
    (void)before;
    unsigned events = 0;
    if (after == ZORK2_LANDING && text_has(response, "conquered the Wizard of Frobozz")) events |= TURN_VICTORY;
    if (text_has(response, "the balloon did not survive") ||
        text_has(response, "crash into the jagged cliffs of the Flathead Mountains") ||
        text_has(response, "Sadly, you were still attached to the ledge")) events |= TURN_WRECK;
    return events;
}

// The demon grants the wish only for all ten of his treasures. Each starts
// in play, and leaves it when he takes one; a treasure that leaves any other
// way (the gnome of Zurich's fee, or left where the explosion brings the roof
// down) can't be replaced. A death sends carried treasures to the Wizard's
// case, where the demon counts them too.
static const uint8_t demon_treasures[] = {
    ZORK2_DRAGON_STATUETTE, ZORK2_BANK_PORTRAIT, ZORK2_FLATHEAD_STAMP, ZORK2_RUBY, ZORK2_GOLD_KEY,
    ZORK2_PEARL_NECKLACE, ZORK2_VIOLIN, ZORK2_GAUDY_CROWN, ZORK2_BANK_BILLS, ZORK2_ZORKMID_COIN,
};

// Whether a treasure was destroyed, alone or in something that held it. What
// the Wizard is given stays with him, and he comes and goes.
static bool treasure_destroyed(unsigned treasure) {
    if (object_buried(treasure)) return true;
    if (object_room(treasure)) return false;
    unsigned outermost = treasure;
    for (unsigned depth = 0; z_parent(outermost) && depth < 16; depth++) outermost = z_parent(outermost);
    return outermost != ZORK2_WIZARD && (outermost == treasure || z_attr(outermost, ATTR_PORTABLE));
}

// The ledge that a room of the volcano opens from, or 0.
static unsigned volcano_ledge(unsigned room) {
    if (room == ZORK2_NARROW_LEDGE || room == ZORK2_LIBRARY) return ZORK2_NARROW_LEDGE;
    if (room == ZORK2_WIDE_LEDGE || room == ZORK2_DUSTY_ROOM) return ZORK2_WIDE_LEDGE;
    return 0;
}

bool zork2_treasure_waits(unsigned ledge, unsigned player) {
    for (unsigned i = 0; i < sizeof demon_treasures; i++) {
        unsigned treasure = demon_treasures[i];
        if (volcano_ledge(object_room(treasure)) == ledge && !carried_by(treasure, player) &&
            !carried_by(treasure, ZORK2_BALLOON)) return true;
    }
    return false;
}

// Dying is the way off a ledge without the balloon: carried treasures go to the
// Wizard's case, where the demon counts them. So do the black sphere and the
// wand, which are no use there.
bool zork2_can_win_stranded(unsigned ledge, unsigned player) {
    enum { REVIVALS = 3 };
    unsigned other = ledge == ZORK2_NARROW_LEDGE ? ZORK2_WIDE_LEDGE : ZORK2_NARROW_LEDGE;
    return z_global(ZORK2_DEATHS) < REVIVALS && !zork2_treasure_waits(other, player) &&
           !volcano_ledge(object_room(ZORK2_OBSIDIAN_SPHERE)) && !carried_by(ZORK2_WAND, player);
}

// Whether the candy still has to be fetched by someone small.
static bool zork2_candy_unfetched(void) {
    if (z_global(ZORK2_LIZARD_ASLEEP)) return false;
    if (!z_attr(ZORK2_CANDY, ZORK2_ATTR_TOUCHED)) return true;
    unsigned holder = z_parent(ZORK2_CANDY);
    return holder == ZORK2_POOL_ROOM || holder == ZORK2_POSTS_ROOM;
}

// The candy is the only thing that puts the lizard on the Guarded Room's door
// to sleep, and behind that door is the black sphere that summons the demon.
// Both are treasures, so either gnome takes them for good. seen holds a bit
// for each found in play since the game started or was restored, and one for
// the demon having appeared, after which the sphere is no longer needed.
const char *zork2_dead_end(uint64_t *seen, uint64_t alerted, uint64_t *kind) {
    enum { CANDY_SEEN = 1u << 8, SPHERE_SEEN = 1u << 9, DEMON_SEEN = 1u << 10 };
    if (object_in_play(ZORK2_CANDY)) *seen |= CANDY_SEEN;
    if (object_in_play(ZORK2_OBSIDIAN_SPHERE)) *seen |= SPHERE_SEEN;
    if (object_in_play(ZORK2_DEMON)) *seen |= DEMON_SEEN;
    if (!(alerted & 4) && (*seen & CANDY_SEEN) && !object_in_play(ZORK2_CANDY) && !z_global(ZORK2_LIZARD_ASLEEP)) {
        *kind = 4;
        return lost_for_good(1, ZORK2_CANDY);
    }
    if (!(alerted & 8) && (*seen & SPHERE_SEEN) && !(*seen & DEMON_SEEN) && !object_in_play(ZORK2_OBSIDIAN_SPHERE)) {
        *kind = 8;
        return lost_for_good(1, ZORK2_OBSIDIAN_SPHERE);
    }
    // A death sends the black sphere or the wand to the Wizard's case. Only the
    // wand opens that, and only the sphere's demon can win the wand.
    enum { SPHERE_IN_CASE = 1ull << 34, WAND_IN_CASE = 1ull << 35 };
    if (!(alerted & SPHERE_IN_CASE) && !(*seen & DEMON_SEEN) &&
        z_parent(ZORK2_OBSIDIAN_SPHERE) == ZORK2_TROPHY_CABINET) {
        *kind = SPHERE_IN_CASE;
        return "The Wizard's case holds the black sphere";
    }
    if (!(alerted & WAND_IN_CASE) && z_parent(ZORK2_WAND) == ZORK2_TROPHY_CABINET) {
        *kind = WAND_IN_CASE;
        return "The Wizard's case holds his wand";
    }
    // The black sphere comes only from the red, blue and clear ones, put on
    // their stands together. Either gnome takes one as his fee, and the gas in
    // the cage over the red one ruins its room. If the cage falls on the robot
    // instead, the story leaves that sphere under it, hidden for good.
    static const uint8_t crystals[] = {ZORK2_RUBY_SPHERE, ZORK2_SAPPHIRE_SPHERE, ZORK2_DIAMOND_SPHERE};
    enum { CRYSTAL = 1u << 29 }; // and the next two bits
    for (unsigned i = 0; i < sizeof crystals; i++) {
        uint32_t bit = (uint32_t)CRYSTAL << i;
        bool caged = crystals[i] == ZORK2_RUBY_SPHERE && z_attr(ZORK2_RUBY_SPHERE, ZORK2_ATTR_INVISIBLE) &&
                     !object_in_play(ZORK2_ROBOT);
        if (!(alerted & bit) && (lost_since_seen(crystals[i], seen, bit) || caged) && !(*seen & SPHERE_SEEN)) {
            *kind = bit;
            return lost_for_good(1, crystals[i]);
        }
    }
    // The princess wakes, walks to the gazebo and soon leaves. The unicorn
    // gives up its key then, but only to someone who is there.
    enum { PRINCESS_GONE = 1u << 27, WISH_WASTED = 1u << 28 };
    if (!(alerted & PRINCESS_GONE) && !z_parent(ZORK2_PRINCESS) && z_parent(ZORK2_GOLD_KEY) == ZORK2_UNICORN_26) {
        *kind = PRINCESS_GONE;
        return "The princess left without you";
    }
    // The demon grants one wish, and only he can part the Wizard from his wand.
    unsigned wand_holder = z_parent(ZORK2_WAND);
    if (!(alerted & WISH_WASTED) && z_parent(ZORK2_DEMON) && z_attr(ZORK2_DEMON, ZORK2_ATTR_INVISIBLE) &&
        !z_attr(ZORK2_WAND, ZORK2_ATTR_TOUCHED) && (!wand_holder || wand_holder == ZORK2_WIZARD)) {
        *kind = WISH_WASTED;
        return "The demon's one wish is spent";
    }
    // The red cake is the only thing that dries the pool over the candy. The
    // Tiny Room's key falls out of reach unless the place mat is under the
    // door, and behind that door is the blue sphere. The brick is the only
    // way into the safe that holds the crown. Cerberus takes only his collar,
    // and the way out at the end takes the wand.
    enum { RED_CAKE = 1u << 16, IRON_KEY = 1u << 17, BRICK = 1u << 18, COLLAR = 1u << 19, WAND = 1u << 20 };
    if (!(alerted & RED_CAKE) && lost_since_seen(ZORK2_RED_CAKE, seen, RED_CAKE) &&
        !z_attr(ZORK2_CANDY, ZORK2_ATTR_TOUCHED) && !z_global(ZORK2_LIZARD_ASLEEP)) {
        *kind = RED_CAKE;
        return lost_for_good(1, ZORK2_RED_CAKE);
    }
    // The green cake shrinks the player to reach the candy and the blue one
    // brings them back. Eaten anywhere else, either is wasted.
    enum { BLUE_CAKE = 1u << 25, GREEN_CAKE = 1u << 26 };
    unsigned place = z_global(Z_GLOBAL_LOCATION);
    bool small = place == ZORK2_POSTS_ROOM || place == ZORK2_POOL_ROOM;
    if (!(alerted & BLUE_CAKE) && lost_since_seen(ZORK2_BLUE_CAKE, seen, BLUE_CAKE) &&
        (small || zork2_candy_unfetched())) {
        *kind = BLUE_CAKE;
        return lost_for_good(1, ZORK2_BLUE_CAKE);
    }
    if (!(alerted & GREEN_CAKE) && lost_since_seen(ZORK2_GREEN_CAKE, seen, GREEN_CAKE) && !small &&
        zork2_candy_unfetched()) {
        *kind = GREEN_CAKE;
        return lost_for_good(1, ZORK2_GREEN_CAKE);
    }
    if (!(alerted & IRON_KEY) && lost_since_seen(ZORK2_RUSTY_IRON_KEY, seen, IRON_KEY) &&
        !z_global(ZORK2_OAK_DOOR_UNLOCKED) && z_global(ZORK2_ON_PLACE_MAT) != ZORK2_RUSTY_IRON_KEY) {
        *kind = IRON_KEY;
        return lost_for_good(1, ZORK2_RUSTY_IRON_KEY);
    }
    // The key starts in the lock's far side, and only the letter opener fits to
    // push it out. It burns, and the balloon's receptacle takes it as fuel.
    enum { LETTER_OPENER = 1ull << 32 };
    if (!(alerted & LETTER_OPENER) && lost_since_seen(ZORK2_LETTER_OPENER, seen, LETTER_OPENER) &&
        z_parent(ZORK2_RUSTY_IRON_KEY) == ZORK2_KEYHOLE_108 && !z_global(ZORK2_OAK_DOOR_UNLOCKED)) {
        *kind = LETTER_OPENER;
        return lost_for_good(1, ZORK2_LETTER_OPENER);
    }
    if (!(alerted & BRICK) && lost_since_seen(ZORK2_BRICK, seen, BRICK) && !z_attr(ZORK2_BOX, ATTR_OPEN)) {
        *kind = BRICK;
        return "No brick left for the safe";
    }
    // Only a match lights the brick's fuse. A count of 1 is already empty, but
    // the last match may still be burning.
    enum { MATCHES_GONE = 1u << 21, LAMP_GONE = 1u << 22 };
    bool match = object_in_play(ZORK2_MATCHBOOK) &&
                 (z_global(ZORK2_MATCH_COUNT) > 1 || z_attr(ZORK2_MATCHBOOK, ATTR_LIT));
    bool safe_shut = !z_attr(ZORK2_BOX, ATTR_OPEN);
    if (!(alerted & MATCHES_GONE) && !match && safe_shut && !zork2_fuse_burning()) {
        *kind = MATCHES_GONE;
        return "No matches left for the fuse";
    }
    // Nothing else makes a fuse: other papers put in the brick just burn up.
    enum { FUSE_GONE = 1u << 23, BALLOON_GONE = 1u << 24 };
    if (!(alerted & FUSE_GONE) && lost_since_seen(ZORK2_BLACK_STRING, seen, FUSE_GONE) && safe_shut) {
        *kind = FUSE_GONE;
        return lost_for_good(1, ZORK2_BLACK_STRING);
    }
    // Only the balloon reaches the volcano's ledges. The coin and stamp start at
    // the narrow one and the crown at the wide one, and others may be left
    // there; what is beside the player can still be taken. The black sphere is
    // lost even in hand, because dying is the only other way down. The balloon's
    // fuel is no worry: several papers will do.
    unsigned ledge = volcano_ledge(z_global(Z_GLOBAL_LOCATION));
    bool ledge_treasure = !(*seen & DEMON_SEEN) && volcano_ledge(object_room(ZORK2_OBSIDIAN_SPHERE));
    for (unsigned i = 0; i < sizeof demon_treasures; i++) {
        unsigned left_on = volcano_ledge(object_room(demon_treasures[i]));
        ledge_treasure |= left_on && left_on != ledge;
    }
    if (!(alerted & BALLOON_GONE) && lost_since_seen(ZORK2_BALLOON, seen, BALLOON_GONE) && ledge_treasure) {
        *kind = BALLOON_GONE;
        return "The balloon is gone";
    }
    // Matches are too few to replace the lamp while the safe is still to do.
    // The Crypt needs no light: its way out only shows in the dark. So the glow
    // of the Wizard's Fluoresce spell, which never fades, hides that way out.
    unsigned room = z_global(Z_GLOBAL_LOCATION);
    enum { GLOWING = 1ull << 33 };
    if (!(alerted & (GLOWING | LAMP_GONE)) && zork2_player_always_lit() && !z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN)) {
        *kind = GLOWING;
        return "You glow, and the last door needs the dark";
    }
    if (!(alerted & LAMP_GONE) && !zork2_player_always_lit() && (!match || safe_shut) && room != ZORK2_CRYPT_ANTEROOM &&
        room != ZORK2_CRYPT && room != ZORK2_LANDING) {
        if (!object_in_play(ZORK2_LAMP)) {
            *kind = LAMP_GONE;
            return lost_for_good(1, ZORK2_LAMP);
        }
        if (!z_lantern_has_fuel()) {
            *kind = LAMP_GONE;
            return "The lamp has burned out";
        }
    }
    if (!(alerted & COLLAR) && lost_since_seen(ZORK2_DOG_COLLAR, seen, COLLAR)) {
        *kind = COLLAR;
        return lost_for_good(1, ZORK2_DOG_COLLAR);
    }
    // The Wizard carries the wand in and out of play until the player has it.
    if (!(alerted & WAND) && z_attr(ZORK2_WAND, ZORK2_ATTR_TOUCHED) && lost_since_seen(ZORK2_WAND, seen, WAND)) {
        *kind = WAND;
        return lost_for_good(1, ZORK2_WAND);
    }
    if (!(alerted & 1) && z_global(Z_GLOBAL_LOCATION) == ZORK2_BANK_SMALL_ROOM &&
        z_parent(ZORK2_GNOME_OF_ZURICH) != ZORK2_BANK_SMALL_ROOM && !zork2_curtain_turns_remaining() &&
        !zork2_gnome_coming() && !zork2_gnome_turns_remaining()) {
        *kind = 1;
        return "Trapped in the Small Room";
    }
    unsigned gone = 0;
    for (unsigned i = 0; i < sizeof demon_treasures; i++) gone += treasure_destroyed(demon_treasures[i]);
    if (!(alerted & 2) && gone > z_global(ZORK2_DEMON_GIFTS)) {
        *kind = 2;
        return "The demon's fee can't be paid";
    }
    return NULL;
}

// The oak door's rusty key turns in its lock only "with hands": the story's
// TURN asks for a tool, and its keyhole takes the key but not LOCK or UNLOCK.
// Only the key in this side's lock turns; from the far side the story's own
// reply stands.
enum { ALIAS_WORDS = 8, ALIAS_WORD_SIZE = 12 };

static unsigned alias_words(const char *line, char words[ALIAS_WORDS][ALIAS_WORD_SIZE]) {
    unsigned count = 0;
    while (*line) {
        while (*line == ' ') line++;
        if (!*line) break;
        if (count == ALIAS_WORDS) return 0;
        unsigned length = 0;
        while (*line && *line != ' ') {
            if (length + 1 == ALIAS_WORD_SIZE) return 0;
            words[count][length++] = text_lower(*line++);
        }
        words[count][length] = 0;
        if (!text_equal(words[count], "the")) count++;
    }
    return count;
}

// The words from *at that name the rusty key, ending with "key".
static bool alias_key(char words[][ALIAS_WORD_SIZE], unsigned count, unsigned *at) {
    while (*at < count && (text_equal(words[*at], "rusty") || text_equal(words[*at], "iron"))) (*at)++;
    return *at < count && text_equal(words[(*at)++], "key");
}

static bool alias_keyhole(char words[][ALIAS_WORD_SIZE], unsigned count, unsigned *at) {
    return *at < count && (text_equal(words[*at], "keyhole") || text_equal(words[*at], "lock")) && ++*at;
}

static bool alias_word(char words[][ALIAS_WORD_SIZE], unsigned count, unsigned *at, const char *word) {
    return *at < count && text_equal(words[*at], word) && ++*at;
}

bool zork2_command_alias(const char *line, char *out, unsigned capacity) {
    unsigned room = z_global(Z_GLOBAL_LOCATION);
    if (room != ZORK2_TINY_ROOM && room != ZORK2_DREARY_ROOM) return false;
    unsigned keyhole = room == ZORK2_TINY_ROOM ? ZORK2_KEYHOLE_130 : ZORK2_KEYHOLE_108;
    bool in_lock = z_parent(ZORK2_RUSTY_IRON_KEY) == keyhole;
    char words[ALIAS_WORDS][ALIAS_WORD_SIZE];
    unsigned count = alias_words(line, words), at = 1;
    if (!count) return false;
    const char *alias = NULL;
    if (text_equal(words[0], "turn")) {
        bool named;
        if (alias_key(words, count, &at)) {
            // TURN KEY, or TURN KEY IN KEYHOLE.
            named = at == count || (alias_word(words, count, &at, "in") && alias_keyhole(words, count, &at));
        } else {
            // TURN KEYHOLE WITH KEY.
            at = 1;
            named = alias_keyhole(words, count, &at) && alias_word(words, count, &at, "with") &&
                    alias_key(words, count, &at);
        }
        if (named && at == count && in_lock) alias = "turn key with hands";
    } else if (text_equal(words[0], "unlock") || text_equal(words[0], "lock")) {
        // UNLOCK KEYHOLE WITH KEY. A key already in the lock turns there when
        // that does what was asked; otherwise the door takes the command.
        bool unlock = text_equal(words[0], "unlock");
        if (alias_keyhole(words, count, &at) && alias_word(words, count, &at, "with") &&
            alias_key(words, count, &at) && at == count) {
            bool unlocked = z_global(ZORK2_OAK_DOOR_UNLOCKED);
            alias = in_lock && unlock != unlocked ? "turn key with hands" :
                    unlock ? "unlock door with key" : "lock door with key";
        }
    }
    if (!alias) return false;
    out[0] = 0;
    return append_text(out, capacity, alias);
}
