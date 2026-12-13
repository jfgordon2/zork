#include "rules.h"
#include "ids.h"
#include "../turn_events.h"
#include "../../chapter.h"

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
