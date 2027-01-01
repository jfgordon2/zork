#include "rules.h"
#include "ids.h"
#include "royal_puzzle.h"
#include "../../zmachine.h"
#include "../turn_events.h"
#include "../../chapter.h"

unsigned zork3_turn_events(unsigned before, unsigned after, const char *response) {
    unsigned events = 0;
    if (after == ZORK3_TREASURY && text_has(response, "Your potential is")) events |= TURN_VICTORY;
    if (after == ZORK3_ENDLESS_STAIR && text_has(response, "You have died") && text_has(response, "awakening"))
        events |= TURN_REVIVAL;
    if (dungeon_admission(2, before, after) &&
        text_has(response, "The knock reverberates along the hall") &&
        text_has(response, "I am the Master of the Dungeon")) events |= TURN_DUNGEON_ADMISSION;
    return events;
}

static bool strange_key_stranded(bool repellent_lost);

// In the Royal Puzzle the story takes what is left on other squares out of the
// object tree, and lists it by square until the player walks back.
static bool puzzle_holds(unsigned object) {
    enum { LIST_WORDS = 8 }; // a count, then the objects
    const uint8_t *lists = z_dynamic() + z_global(ZORK3_PUZZLE_ITEMS);
    unsigned here = z_global(ZORK3_PUZZLE_SQUARE);
    if (z_parent(object)) return false;
    for (unsigned square = 1; square <= PUZZLE_SQUARES; square++, lists += 2 * LIST_WORDS) {
        // The player's own square is back in the tree, so its list is old.
        if (square == here && z_global(Z_GLOBAL_LOCATION) == ZORK3_ROYAL_PUZZLE_ROOM) continue;
        for (unsigned i = 1; i <= lists[1] && i < LIST_WORDS; i++)
            if ((lists[2 * i] << 8 | lists[2 * i + 1]) == (int)object) return true;
    }
    return false;
}

static bool in_play(unsigned object) { return object_in_play(object) || puzzle_holds(object); }

// A way to die in the puzzle is also a way out of it. The Dungeon Master
// revives the player outside, with what they carried in reach nearby, but only
// three times. Only the sword will do it.
static bool puzzle_sword_way_out(void) {
    enum { REVIVALS = 3 };
    unsigned holder = z_parent(ZORK3_SWORD);
    return z_global(ZORK3_DEATHS) < REVIVALS &&
           (holder == ZORK3_PLAYER || holder == ZORK3_ROYAL_PUZZLE_ROOM || puzzle_holds(ZORK3_SWORD));
}

// The Royal Puzzle is won by carrying its book up the ladder block, once that
// stands beside the opening. Most pushes make that impossible.
static bool puzzle_lost(void) {
    enum { MARBLE = 1, SANDSTONE = 0xffff, LADDER = 0xfffe, BAD_LADDER = 0xfffd };
    if (z_global(Z_GLOBAL_LOCATION) != ZORK3_ROYAL_PUZZLE_ROOM || puzzle_sword_way_out()) return false;
    const uint8_t *blocks = z_dynamic() + z_global(ZORK3_PUZZLE_BLOCKS) + 2; // squares count from 1
    PuzzlePosition at = {.player = (uint8_t)(z_global(ZORK3_PUZZLE_SQUARE) - 1),
                         .book = z_attr(ZORK3_ANCIENT_BOOK, ZORK3_ATTR_TOUCHED)};
    if (at.player >= PUZZLE_SQUARES) return false;
    for (unsigned square = 0; square < PUZZLE_SQUARES; square++) {
        switch (blocks[2 * square] << 8 | blocks[2 * square + 1]) {
        case MARBLE: at.marble |= PUZZLE_BIT(square); break;
        case SANDSTONE: at.sandstone |= PUZZLE_BIT(square); break;
        case LADDER: at.ladder = (uint8_t)square; break;
        case BAD_LADDER: at.bad_ladder = (uint8_t)square; break;
        default: break;
        }
    }
    return !puzzle_winnable(&at);
}

// The man at the cliff gives the wooden staff to a player he pulls up from the
// ledge, once he has the chest. He comes only once: he leaves for good if the player leaves the ledge
// before tying on the chest, tires of waiting, or finds nobody there when he
// drops the rope back. Until then he has the chest and the rope is up.
bool zork3_cliff_man_gone(void) {
    bool has_chest = z_parent(ZORK3_CHEST) == ZORK3_CLIFF_TOP_MAN;
    return z_global(ZORK3_CLIFF_MAN_CAME) && !z_global(ZORK3_CLIFF_MAN_HERE) &&
           !(has_chest && !z_global(ZORK3_CLIFF_ROPE_LOWERED));
}

// To become the Dungeon Master the player needs his costume: the hood and
// cloak, the amulet and ring, the key, the wooden staff and the lore book.
// The flaming pit takes whatever is thrown in for good, and attacking the man
// at the cliff with the sword breaks the staff. seen holds a bit for each piece
// found in play since the game started or was restored.
// Bits: 1 stranded key, 2 broken staff, 4 << i costume piece i, 1 << 12 and
// 1 << 13 the light, 1 << 14 the waybread, 1 << 15 the cell, 1 << 16 the puzzle,
// 1 << 17 the man at the cliff, 1 << 18 the repellent, 1 << 19 the chest.
const char *zork3_dead_end(uint64_t *seen, uint64_t alerted, uint64_t *kind) {
    static const uint8_t costume[] = {ZORK3_HOOD, ZORK3_CLOAK, ZORK3_GOLDEN_AMULET, ZORK3_GOLDEN_RING,
                                      ZORK3_STRANGE_KEY, ZORK3_WOODEN_STAFF, ZORK3_ANCIENT_BOOK};
    enum { STRANDED_KEY = 1, BROKEN_STAFF = 2, COSTUME_LOST = 4 };
    if (z_parent(ZORK3_BROKEN_STAFF) && !(alerted & BROKEN_STAFF)) {
        *kind = BROKEN_STAFF;
        return "The wooden staff is broken";
    }
    for (unsigned i = 0; i < sizeof costume; i++) {
        uint32_t bit = (uint32_t)COSTUME_LOST << i;
        // The ring hidden under the gold machine's seat is out of play until
        // the player finds it there in another era.
        bool hidden = (costume[i] == ZORK3_GOLDEN_RING && z_global(ZORK3_RING_HIDDEN)) ||
                      (costume[i] == ZORK3_WOODEN_STAFF && z_parent(ZORK3_BROKEN_STAFF));
        if (in_play(costume[i])) *seen |= bit;
        else if ((*seen & bit) && !(alerted & bit) && !hidden) {
            *kind = bit;
            return lost_for_good(2, costume[i]);
        }
    }
    enum { NO_STAFF = 1u << 17, CHEST = 1u << 19 };
    bool chest_lost = lost_since_seen(ZORK3_CHEST, seen, CHEST) && !puzzle_holds(ZORK3_CHEST) &&
                      z_parent(ZORK3_CHEST) != ZORK3_CLIFF_TOP_MAN;
    unsigned staff_bit = COSTUME_LOST << 5;
    if (!(alerted & NO_STAFF) && !(*seen & staff_bit) && !z_parent(ZORK3_BROKEN_STAFF) && (chest_lost || zork3_cliff_man_gone())) {
        *kind = NO_STAFF;
        return chest_lost ? lost_for_good(2, ZORK3_CHEST) : "The man at the cliff won't be back";
    }
    // The lake puts out the lamp and the torch for good, swapping each for a
    // dead one on the bottom, and the hints say a light is needed later on.
    enum { LIGHT_SEEN = 1u << 12, NO_LIGHT = 1u << 13 };
    bool light = in_play(ZORK3_LAMP_126) || in_play(ZORK3_TORCH);
    if (light) *seen |= LIGHT_SEEN;
    else if ((*seen & LIGHT_SEEN) && !(alerted & NO_LIGHT)) {
        *kind = NO_LIGHT;
        return "No light source left";
    }
    // The old man opens the secret door only for the waybread. The door is
    // hidden until he does, whether or not he has come to the room yet.
    enum { WAYBREAD = 1u << 14, SEALED_CELL = 1u << 15 };
    if (!(alerted & WAYBREAD) && lost_since_seen(ZORK3_WAYBREAD, seen, WAYBREAD) && !puzzle_holds(ZORK3_WAYBREAD) &&
        z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ZORK3_ATTR_INVISIBLE)) {
        *kind = WAYBREAD;
        return lost_for_good(2, ZORK3_WAYBREAD);
    }
    // Any cell but the fourth, moved by the button with the player inside,
    // has no way out, and the Dungeon Master can't hear from it.
    if (!(alerted & SEALED_CELL) && z_global(Z_GLOBAL_LOCATION) == ZORK3_PRISON_CELL_ISOLATED) {
        *kind = SEALED_CELL;
        return "Sealed in the wrong cell";
    }
    enum { PUZZLE_LOST = 1u << 16 };
    if (!(alerted & PUZZLE_LOST) && puzzle_lost()) {
        *kind = PUZZLE_LOST;
        return "The puzzle can't be solved now";
    }
    enum { REPELLENT = 1u << 18 };
    bool repellent_lost = lost_since_seen(ZORK3_GRUE_REPELLENT, seen, REPELLENT) && !puzzle_holds(ZORK3_GRUE_REPELLENT);
    if (!(alerted & STRANDED_KEY) && strange_key_stranded(repellent_lost)) {
        *kind = STRANDED_KEY;
        // The key may be in the player's hands, so say what cut it off.
        return z_global(ZORK3_EARTHQUAKE_DONE) ? "The earthquake trapped the strange key" : "The strange key is out of reach";
    }
    return NULL;
}

static bool south_of_lake(unsigned room) {
    return room == ZORK3_KEY_ROOM || room == ZORK3_DARK_PLACE_155 || room == ZORK3_DARK_PLACE_177 ||
           room == ZORK3_AQUEDUCT || room == ZORK3_HIGH_ARCH;
}

// The bronze door needs the strange key from the Key Room, south of the lake.
// Lights can't cross the lake, so the dark beyond it needs the grue repellent,
// whose one spray lasts only a few turns; the way on is the aqueduct below the
// Key Room's manhole. With the spray gone, a key left south of the lake can't
// be fetched. The earthquake, which comes on a clock from the start of the game
// wherever the player is, breaks the aqueduct, and then nothing brings the key
// out: the spray wears off before a player carrying it is back past the dark,
// and a death sends it back to the Key Room.
static bool strange_key_stranded(bool repellent_lost) {
    if (!south_of_lake(object_room(ZORK3_STRANGE_KEY))) return false;
    if (z_global(ZORK3_EARTHQUAKE_DONE)) return true;
    if (!(z_global(ZORK3_REPELLENT_USED) || repellent_lost) || zork3_repellent_working()) return false;
    return !south_of_lake(z_global(Z_GLOBAL_LOCATION));
}
