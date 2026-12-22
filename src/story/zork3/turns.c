#include "rules.h"
#include "ids.h"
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

static bool strange_key_stranded(void);

// The Royal Puzzle's only way out is up the ladder block once it is beside the
// opening. A search of every position the player can reach found no way out of
// any with that block on one of these squares, numbered from 1 by rows of six.
// Other positions are lost too, but telling which takes the whole search.
static bool puzzle_ladder_stuck(void) {
    enum { SQUARES = 36, LADDER_BLOCK = 0xfffe };
#define SQUARE(n) (1ull << (n))
    static const uint64_t stuck = SQUARE(1) | SQUARE(4) | SQUARE(5) | SQUARE(6) | SQUARE(7) | SQUARE(12) | SQUARE(13) |
        SQUARE(18) | SQUARE(19) | SQUARE(24) | SQUARE(25) | SQUARE(26) | SQUARE(30) | SQUARE(33) | SQUARE(34) | SQUARE(35);
#undef SQUARE
    if (z_global(Z_GLOBAL_LOCATION) != ZORK3_ROYAL_PUZZLE_ROOM) return false;
    const uint8_t *blocks = z_dynamic() + z_global(ZORK3_PUZZLE_BLOCKS);
    for (unsigned square = 1; square <= SQUARES; square++)
        if ((blocks[2 * square] << 8 | blocks[2 * square + 1]) == LADDER_BLOCK) return (stuck >> square) & 1;
    return false;
}

// To become the Dungeon Master the player needs his costume: the hood and
// cloak, the amulet and ring, the key, the wooden staff and the lore book.
// The flaming pit takes whatever is thrown in for good, and attacking the man
// at the cliff with the sword breaks the staff. seen holds a bit for each piece
// found in play since the game started or was restored.
// Bits: 1 stranded key, 2 broken staff, 4 << i costume piece i, 1 << 12 and
// 1 << 13 the light, 1 << 14 the waybread, 1 << 15 the cell, 1 << 16 the puzzle.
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
        if (object_in_play(costume[i])) *seen |= bit;
        else if ((*seen & bit) && !(alerted & bit) && !hidden) {
            *kind = bit;
            return lost_for_good(2, costume[i]);
        }
    }
    // The lake puts out the lamp and the torch for good, swapping each for a
    // dead one on the bottom, and the hints say a light is needed later on.
    enum { LIGHT_SEEN = 1u << 12, NO_LIGHT = 1u << 13 };
    bool light = object_in_play(ZORK3_LAMP_126) || object_in_play(ZORK3_TORCH);
    if (light) *seen |= LIGHT_SEEN;
    else if ((*seen & LIGHT_SEEN) && !(alerted & NO_LIGHT)) {
        *kind = NO_LIGHT;
        return "No light source left";
    }
    // The old man opens the secret door only for the waybread. The door is
    // hidden until he does, whether or not he has come to the room yet.
    enum { WAYBREAD = 1u << 14, SEALED_CELL = 1u << 15 };
    if (!(alerted & WAYBREAD) && lost_since_seen(ZORK3_WAYBREAD, seen, WAYBREAD) &&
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
    enum { PUZZLE_STUCK = 1u << 16 };
    if (!(alerted & PUZZLE_STUCK) && puzzle_ladder_stuck()) {
        *kind = PUZZLE_STUCK;
        return "No way out of the puzzle is left";
    }
    if (!(alerted & STRANDED_KEY) && strange_key_stranded()) {
        *kind = STRANDED_KEY;
        return "The strange key is out of reach";
    }
    return NULL;
}

// The bronze door needs the strange key from the Key Room, south of the lake.
// Lights can't cross the lake, so the dark beyond it needs the grue repellent,
// whose one spray lasts only a few turns; the way on is the aqueduct below the
// Key Room's manhole. Once the earthquake breaks the aqueduct, a key still in
// the Key Room, the dark between it and the lake, or the aqueduct short of the
// break can't be brought out.
static bool strange_key_stranded(void) {
    if (!z_global(ZORK3_EARTHQUAKE_DONE) || !z_global(ZORK3_REPELLENT_USED) || zork3_repellent_working())
        return false;
    // Rooms hang from one object at the top of the tree; climb to the room.
    unsigned place = z_parent(ZORK3_STRANGE_KEY);
    for (unsigned depth = 0; place && z_parent(z_parent(place)) && depth < 8; depth++) {
        if (place == ZORK3_PLAYER) {
            place = z_global(Z_GLOBAL_LOCATION);
            break;
        }
        place = z_parent(place);
    }
    if (place != ZORK3_KEY_ROOM && place != ZORK3_DARK_PLACE_155 && place != ZORK3_DARK_PLACE_177 &&
        place != ZORK3_AQUEDUCT && place != ZORK3_HIGH_ARCH)
        return false;
    return true;
}
