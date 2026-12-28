#include "rules.h"
#include "ids.h"
#include "../../zmachine.h"
#include "../attributes.h"
#include "../turn_events.h"
#include "../../chapter.h"

// What Zork I learns from the player's turns: the cyclops's name, which the
// speech keyboard keeps hidden until the player reads the altar's commandment.

bool zork1_clue_found(const char *response) {
    if (zork1_cyclops_clue_read() || !text_has(response, "Commandment #12592")) return false;
    zork1_mark_cyclops_clue_read();
    return true;
}

bool zork1_word_hidden(const char *word) {
    return !zork1_cyclops_clue_read() && (text_equal(word, "odysseus") || text_equal(word, "ulysses"));
}

unsigned zork1_turn_events(unsigned before, unsigned after, const char *response) {
    zork1_show_songbird(after == ZORK1_FOREST_PATH && text_has(response, "flies a lovely songbird"));
    unsigned events = 0;
    if (zork1_barrow_finished() && text_has(response, "mastered the first part")) events |= TURN_VICTORY;
    if (before != after && text_has(response, "bat grabs you by the scruff")) events |= TURN_BAT_CARRY;
    return events;
}

// A run can't be won once the score can't reach 350: a death's 10-point
// penalty, or a treasure gone from play (the egg and canary broken, the
// painting burned, a treasure lost in the river). seen holds a bit for each
// treasure found in play since the game started or was restored.
static bool in_temple(unsigned room) {
    return room == ZORK1_TORCH_ROOM || room == ZORK1_TEMPLE || room == ZORK1_ALTAR || room == ZORK1_EGYPTIAN_ROOM;
}

// The torch, the coffin with its sceptre, and the exorcism's bell, book and
// candles start below the Dome Room. The Altar's way down is one-way.
static bool temple_holds_something(void) {
    static const uint8_t needed[] = {ZORK1_TORCH,     ZORK1_COFFIN,      ZORK1_SCEPTRE,
                                     ZORK1_BRASS_BELL, ZORK1_BLACK_BOOK, ZORK1_CANDLES};
    for (unsigned i = 0; i < sizeof needed; i++) {
        if (in_temple(object_room(needed[i]))) return true;
    }
    return false;
}

// Tools nothing else stands in for, each needed until its job is done. In the
// story, hands, blades and the other tools are all refused, and the machine
// turns anything but coal into slag.
static bool tool_needed(unsigned tool) {
    switch (tool) {
    case ZORK1_SCREWDRIVER:
    case ZORK1_COAL: // the diamond is made from the coal with the screwdriver
        return !object_in_play(ZORK1_DIAMOND) && !z_attr(ZORK1_DIAMOND, ZORK1_ATTR_TOUCHED);
    case ZORK1_SHOVEL: return z_attr(ZORK1_SCARAB, ZORK1_ATTR_INVISIBLE); // still buried
    case ZORK1_AIR_PUMP: // the boat reaches the buoy holding the emerald, and deflates
        return !object_in_play(ZORK1_MAGIC_BOAT) && !z_attr(ZORK1_RED_BUOY, ZORK1_ATTR_TOUCHED);
    case ZORK1_WRENCH: // the dam's bolt drains the reservoir, uncovering the trunk
        return !z_global(ZORK1_SLUICES_OPEN) && !z_global(ZORK1_RESERVOIR_DRAINED) &&
               !z_attr(ZORK1_TRUNK_OF_JEWELS, ZORK1_ATTR_TOUCHED);
    case ZORK1_ROPE: return !z_global(ZORK1_DOME_ROPE_TIED) && temple_holds_something();
    default: return false;
    }
}

static bool thief_has(unsigned object) {
    for (unsigned depth = 0; object && depth < 16; depth++) {
        object = z_parent(object);
        if (object == ZORK1_THIEF) return true;
    }
    return false;
}

// A treasure inside something plain in his bag, as the egg in its nest or the
// emerald in the buoy, is lost with it. One inside another treasure comes back.
static bool thief_hides_treasure(void) {
    for (unsigned id = 1; id <= z_object_count(); id++) {
        if (!award_zork1_treasure(id) || !thief_has(id)) continue;
        unsigned held = id;
        while (z_parent(held) != ZORK1_THIEF) held = z_parent(held);
        if (!award_zork1_treasure(held)) return true;
    }
    return false;
}

// Whether killing the thief now would lose something still needed. His death
// returns only the treasures he holds outright; left alone, he drops the rest.
bool zork1_thief_has_needed(void) {
    static const uint8_t tools[] = {ZORK1_SCREWDRIVER, ZORK1_COAL, ZORK1_SHOVEL, ZORK1_AIR_PUMP, ZORK1_WRENCH, ZORK1_ROPE};
    static const uint8_t supplies[] = {ZORK1_BRASS_BELL, ZORK1_BLACK_BOOK, ZORK1_CANDLES, ZORK1_MATCHBOOK};
    static const uint8_t boats[] = {ZORK1_MAGIC_BOAT, ZORK1_PILE_OF_PLASTIC, ZORK1_PUNCTURED_BOAT};
    if (!z_parent(ZORK1_THIEF)) return false;
    for (unsigned i = 0; i < sizeof tools; i++)
        if (thief_has(tools[i]) && tool_needed(tools[i])) return true;
    for (unsigned i = 0; i < sizeof supplies; i++)
        if (!z_global(ZORK1_HADES_CLEARED) && thief_has(supplies[i])) return true;
    for (unsigned i = 0; i < sizeof boats; i++)
        if (!z_attr(ZORK1_RED_BUOY, ZORK1_ATTR_TOUCHED) && thief_has(boats[i])) return true;
    if (thief_hides_treasure()) return true;
    return (thief_has(ZORK1_GARLIC) && object_room(ZORK1_JADE_FIGURINE) == ZORK1_BAT_ROOM) ||
           (thief_has(ZORK1_BRASS_LANTERN) && in_temple(object_room(ZORK1_TORCH)));
}

static bool on_east_bank(unsigned room) {
    return room == ZORK1_SANDY_BEACH || room == ZORK1_SANDY_CAVE || room == ZORK1_SHORE || room == ZORK1_FALLS;
}

// Only the boat or the solid rainbow leaves the river's east bank. The boat
// needs its pump if folded, and the tube's gunk and the pump if punctured.
static bool stranded_east(void) {
    if (!on_east_bank(z_global(Z_GLOBAL_LOCATION)) || z_global(ZORK1_RAINBOW_SOLID)) return false;
    bool pump = on_east_bank(object_room(ZORK1_AIR_PUMP));
    return !on_east_bank(object_room(ZORK1_SCEPTRE)) && !on_east_bank(object_room(ZORK1_MAGIC_BOAT)) &&
           !(pump && on_east_bank(object_room(ZORK1_PILE_OF_PLASTIC))) &&
           !(pump && on_east_bank(object_room(ZORK1_PUNCTURED_BOAT)) && on_east_bank(object_room(ZORK1_VISCOUS_MATERIAL)));
}

const char *zork1_dead_end(uint64_t *seen, uint64_t alerted, uint64_t *kind) {
    static uint8_t treasures[ZORK1_TREASURE_COUNT];
    static unsigned treasure_count;
    if (!treasure_count)
        for (unsigned id = 1; id <= z_object_count() && treasure_count < ZORK1_TREASURE_COUNT; id++)
            if (award_zork1_treasure(id)) treasures[treasure_count++] = (uint8_t)id;
    if (z_death_penalty() && !(alerted & 1)) {
        *kind = 1;
        return "Dying cost 10 of the 350 points";
    }
    // Entering Hades takes the bell, the black book, the candles and a match:
    // ringing the bell drops the candles and puts them out, so they are lit
    // again from a match during the ceremony. A count of 1 is already empty.
    // Bits: 1 the death penalty, 2 << i treasure i, 1 << 20 to 1 << 25 the
    // exorcism, 1 << 26 to 1 << 31 the tools, 1 << 32 the troll, 1 << 33 the egg, 1 << 34 light for the torch, 1 << 35 the boat's patch,
    // 1 << 36 the boat, 1 << 37 the garlic,
    // 1 << 38 the river's east bank.
    enum { EXORCISM_LOST = 1u << 20, CANDLES_BURNED = 1u << 24, MATCHES_GONE = 1u << 25 };
    static const uint8_t supplies[] = {ZORK1_BRASS_BELL, ZORK1_BLACK_BOOK, ZORK1_CANDLES, ZORK1_MATCHBOOK};
    bool exorcism_due = !z_global(ZORK1_HADES_CLEARED);
    for (unsigned i = 0; i < sizeof supplies; i++) {
        uint32_t bit = EXORCISM_LOST << i;
        // The bell turns red hot for a while during the ceremony.
        if (object_in_play(supplies[i]) || (supplies[i] == ZORK1_BRASS_BELL && object_in_play(ZORK1_HOT_BELL))) *seen |= bit;
        else if (exorcism_due && (*seen & bit) && !(alerted & bit)) {
            *kind = bit;
            return lost_for_good(0, supplies[i]);
        }
    }
    if (exorcism_due && z_parent(ZORK1_CANDLES) && !zork1_candle_turns_remaining() && !(alerted & CANDLES_BURNED)) {
        *kind = CANDLES_BURNED;
        return "The candles have burned down";
    }
    if (exorcism_due && z_parent(ZORK1_MATCHBOOK) && z_global(ZORK1_MATCH_COUNT) <= 1 && !z_attr(ZORK1_MATCHBOOK, ATTR_LIT) &&
        !(alerted & MATCHES_GONE)) {
        *kind = MATCHES_GONE;
        return "No match left for the candles";
    }
    // Nothing but a blade gets past the troll: bare hands and the rest are
    // suicidal, and he eats what he's given. The sword and the nasty knife
    // are the only blades on his near side.
    enum { TROLL_UNARMED = 1ull << 32 };
    if (!(alerted & TROLL_UNARMED) && object_in_play(ZORK1_TROLL) && !object_in_play(ZORK1_SWORD) &&
        !object_in_play(ZORK1_NASTY_KNIFE) && z_parent(ZORK1_RUSTY_KNIFE) != ZORK1_PLAYER &&
        z_parent(ZORK1_STILETTO) != ZORK1_PLAYER && z_parent(ZORK1_BLOODY_AXE) != ZORK1_PLAYER) {
        *kind = TROLL_UNARMED;
        return "No blade left for the troll";
    }
    // Only the thief opens the egg without breaking it.
    enum { EGG_SEALED = 1ull << 33 };
    if (!(alerted & EGG_SEALED) && !object_in_play(ZORK1_THIEF) && object_in_play(ZORK1_EGG) &&
        !z_attr(ZORK1_EGG, ATTR_OPEN)) {
        *kind = EGG_SEALED;
        return "Only the thief could open the egg";
    }
    // The lantern can't be recharged, and a grue takes anyone who walks in the
    // dark. The torch below the Dome Room is the light that lasts, and the
    // rope can't be tied without light; a match is enough to get it.
    enum { NO_LIGHT = 1ull << 34, BOAT_UNPATCHED = 1ull << 35 };
    if (!(alerted & NO_LIGHT) && !(object_in_play(ZORK1_BRASS_LANTERN) && z_lantern_has_fuel()) &&
        in_temple(object_room(ZORK1_TORCH)) && !in_temple(z_global(Z_GLOBAL_LOCATION)) &&
        !(object_in_play(ZORK1_MATCHBOOK) && (z_global(ZORK1_MATCH_COUNT) > 1 || z_attr(ZORK1_MATCHBOOK, ATTR_LIT))) &&
        !(z_attr(ZORK1_CANDLES, ATTR_LIT) && object_in_play(ZORK1_CANDLES) && !in_temple(object_room(ZORK1_CANDLES)))) {
        *kind = NO_LIGHT;
        return "No light left to reach the torch";
    }
    // A sharp object punctures the boat, and only the tube's gunk patches it.
    if (!(alerted & BOAT_UNPATCHED) && lost_since_seen(ZORK1_VISCOUS_MATERIAL, seen, BOAT_UNPATCHED) &&
        object_in_play(ZORK1_PUNCTURED_BOAT) && !z_attr(ZORK1_RED_BUOY, ZORK1_ATTR_TOUCHED)) {
        *kind = BOAT_UNPATCHED;
        return "Nothing left to patch the boat";
    }
    // Only the boat reaches the buoy on the river, whether folded, inflated or
    // punctured. It burns.
    enum { BOAT_LOST = 1ull << 36, GARLIC_LOST = 1ull << 37 };
    if (object_in_play(ZORK1_MAGIC_BOAT) || object_in_play(ZORK1_PILE_OF_PLASTIC) || object_in_play(ZORK1_PUNCTURED_BOAT))
        *seen |= BOAT_LOST;
    else if ((*seen & BOAT_LOST) && !(alerted & BOAT_LOST) && !z_attr(ZORK1_RED_BUOY, ZORK1_ATTR_TOUCHED)) {
        *kind = BOAT_LOST;
        return lost_for_good(0, ZORK1_MAGIC_BOAT);
    }
    // The bat carries off anyone without garlic, and the thief leaves its room
    // alone, so nothing else brings out the jade.
    if (!(alerted & GARLIC_LOST) && lost_since_seen(ZORK1_GARLIC, seen, GARLIC_LOST) &&
        object_room(ZORK1_JADE_FIGURINE) == ZORK1_BAT_ROOM && z_global(Z_GLOBAL_LOCATION) != ZORK1_BAT_ROOM) {
        *kind = GARLIC_LOST;
        return lost_for_good(0, ZORK1_GARLIC);
    }
    enum { STRANDED = 1ull << 38 };
    if (!(alerted & STRANDED) && stranded_east()) {
        *kind = STRANDED;
        return "No way back across the river";
    }
    static const uint8_t tools[] = {ZORK1_SCREWDRIVER, ZORK1_COAL, ZORK1_SHOVEL, ZORK1_AIR_PUMP, ZORK1_WRENCH, ZORK1_ROPE};
    for (unsigned i = 0; i < sizeof tools; i++) {
        uint32_t bit = 1u << (26 + i);
        if (object_in_play(tools[i])) *seen |= bit;
        else if ((*seen & bit) && !(alerted & bit) && tool_needed(tools[i])) {
            *kind = bit;
            return lost_for_good(0, tools[i]);
        }
    }
    for (unsigned i = 0; i < treasure_count; i++) {
        uint32_t bit = 2u << i;
        if (object_in_play(treasures[i])) *seen |= bit;
        else if ((*seen & bit) && !(alerted & bit)) {
            *kind = bit;
            bool egg = treasures[i] == ZORK1_EGG || treasures[i] == ZORK1_CANARY;
            if (egg && z_parent(ZORK1_BROKEN_EGG)) return "The egg and canary are broken";
            // An egg lost whole takes the canary inside with it.
            return lost_for_good(0, z_parent(treasures[i]) == ZORK1_EGG ? ZORK1_EGG : treasures[i]);
        }
    }
    return NULL;
}
