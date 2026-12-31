#include "rules.h"
#include "ids.h"
#include "../sights.h"
#include "../../text.h"

// What Zork III's text shows: the view the Scenic Vista's indicator names,
// where the Parapet's dial points, and the mirror box's compass arrow, pole
// and pine door.

static uint8_t vista, parapet_dial, mirror_arrow, mirror_pole;
static bool mirror_pine_open;

static void zork3_reset(void) {
    vista = VISTA_UNKNOWN;
    parapet_dial = 1;
    mirror_arrow = 6; // The introductory description points west.
    mirror_pole = MIRROR_POLE_DOWN; // In the stone hole by the west wall.
    mirror_pine_open = false;
}

static bool zork3_watches(unsigned room) {
    return room == ZORK3_SCENIC_VISTA || room == ZORK3_MIRROR_INTERIOR || room == ZORK3_PARAPET;
}

static uint8_t roman_after(const char *text, const char *marker) {
    for (; *text; text++) {
        unsigned i = 0;
        while (marker[i] && text[i] == marker[i]) i++;
        if (marker[i]) continue;
        const char *value = text + i;
        if (value[0] != 'I') return VISTA_UNKNOWN;
        if (value[1] == 'V') return VISTA_IV;
        if (value[1] != 'I') return VISTA_I;
        if (value[2] != 'I') return VISTA_II;
        return VISTA_III;
    }
    return VISTA_UNKNOWN;
}

// The compass direction named after marker (0 for north, clockwise), or the
// arrow's current direction.
static uint8_t direction_after(const char *text, const char *marker) {
    static const char *const directions[] = {
        "north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest"
    };
    for (; *text; text++) {
        unsigned i = 0;
        while (marker[i] && text[i] == marker[i]) i++;
        if (marker[i]) continue;
        const char *value = text + i;
        for (unsigned d = 0; d < sizeof(directions) / sizeof(directions[0]); d++) {
            unsigned j = 0;
            while (directions[d][j] && value[j] == directions[d][j]) j++;
            if (!directions[d][j] && (!value[j] || value[j] == ' ' || value[j] == '.' || value[j] == '\n'))
                return d;
        }
        return mirror_arrow;
    }
    return mirror_arrow;
}

enum {
    VISTA_READS, VISTA_CHANGES, DIAL_POINTS, INDICATOR_POINTS, ROSE_INDICATES, T_BAR_POINTS,
    POLE_RAISED_PHRASE, POLE_HIGHEST, POLE_LIFTED_OUT, POLE_RESTS, POLE_RESTING, POLE_LOWERED_PHRASE,
    POLE_LOWEST, POLE_DROPPED, PINE_OPENS, PINE_SHUTS, PINE_CLOSES
};
static const SightPhrase phrases[] = {
    [VISTA_READS] = SIGHT_PHRASE("reads \""),
    [VISTA_CHANGES] = SIGHT_PHRASE("changes to \""),
    [DIAL_POINTS] = SIGHT_PHRASE("dial now points to "),
    [INDICATOR_POINTS] = SIGHT_PHRASE("indicator points to the number "),
    [ROSE_INDICATES] = SIGHT_PHRASE("arrow on the compass rose now indicates "),
    [T_BAR_POINTS] = SIGHT_PHRASE("arrow and T-bar are pointing "),
    // The pole is up off the floor, or (in the room description) out of the hole by the
    // west wall. "Resting on the stone floor" in the description is left out: the story
    // also prints it for a raised pole.
    [POLE_RAISED_PHRASE] = SIGHT_PHRASE("pole is now slightly above the floor"),
    [POLE_HIGHEST] = SIGHT_PHRASE("pole cannot be raised further"),
    [POLE_LIFTED_OUT] = SIGHT_PHRASE("pole has been lifted out of a hole"),
    // Lowered away from the hole and the channel, the pole rests on the floor.
    [POLE_RESTS] = SIGHT_PHRASE("pole now rests on the stone floor"),
    [POLE_RESTING] = SIGHT_PHRASE("pole is already resting on the floor"),
    // The pole is down in the channel (north or south) or the stone hole (west,
    // where the box starts).
    [POLE_LOWERED_PHRASE] = SIGHT_PHRASE("pole is lowered into the"),
    [POLE_LOWEST] = SIGHT_PHRASE("pole cannot be lowered further"),
    [POLE_DROPPED] = SIGHT_PHRASE("pole has been dropped into"),
    [PINE_OPENS] = SIGHT_PHRASE("pine wall swings open"),
    [PINE_SHUTS] = SIGHT_PHRASE("as you leave, the door swings shut"),
    // The open pine door shuts by itself a couple of turns later, or when the box turns.
    [PINE_CLOSES] = SIGHT_PHRASE("pine wall closes quietly"),
};

static void zork3_observe(unsigned room, const char *line) {
    if (room == ZORK3_SCENIC_VISTA) {
        uint8_t state = roman_after(line, phrases[VISTA_READS].text);
        if (state == VISTA_UNKNOWN) state = roman_after(line, phrases[VISTA_CHANGES].text);
        if (state != VISTA_UNKNOWN) vista = state;
    } else if (room == ZORK3_PARAPET) {
        const char *markers[] = {phrases[DIAL_POINTS].text, phrases[INDICATOR_POINTS].text};
        for (unsigned m = 0; m < sizeof(markers) / sizeof(markers[0]); m++) {
            for (const char *p = line; *p; p++) {
                unsigned i = 0;
                while (markers[m][i] && p[i] == markers[m][i]) i++;
                if (!markers[m][i] && p[i] >= '1' && p[i] <= '8') parapet_dial = p[i] - '0';
            }
        }
    } else {
        mirror_arrow = direction_after(line, phrases[ROSE_INDICATES].text);
        mirror_arrow = direction_after(line, phrases[T_BAR_POINTS].text);
        for (unsigned p = POLE_RAISED_PHRASE; p <= POLE_DROPPED; p++)
            if (text_has(line, phrases[p].text))
                mirror_pole = p < POLE_RESTS             ? MIRROR_POLE_RAISED
                              : p < POLE_LOWERED_PHRASE ? MIRROR_POLE_RESTING
                                                        : MIRROR_POLE_DOWN;
        if (text_has(line, phrases[PINE_OPENS].text)) mirror_pine_open = true;
        if (text_has(line, phrases[PINE_SHUTS].text) || text_has(line, phrases[PINE_CLOSES].text))
            mirror_pine_open = false;
    }
}

// The dial (1 to 8) takes bits 0-2 and the vista bits 3-5. The mirror box
// keeps its arrow in bits 8-10, then the raised pole, the pine door and the resting pole.
enum { VISTA_SHIFT = 3, ARROW_SHIFT = 8, POLE_RAISED = 1u << 11, PINE_OPEN = 1u << 12, POLE_ON_FLOOR = 1u << 13 };

static uint32_t zork3_save(void) {
    return ((parapet_dial - 1u) & 7) | ((vista & 7u) << VISTA_SHIFT) | ((mirror_arrow & 7u) << ARROW_SHIFT) |
           (mirror_pole == MIRROR_POLE_RAISED ? POLE_RAISED : 0) |
           (mirror_pole == MIRROR_POLE_RESTING ? POLE_ON_FLOOR : 0) | (mirror_pine_open ? PINE_OPEN : 0);
}

static void zork3_restore(uint32_t bits) {
    parapet_dial = (bits & 7) + 1;
    uint8_t saved_vista = (bits >> VISTA_SHIFT) & 7;
    if (saved_vista <= VISTA_IV) vista = saved_vista;
    mirror_arrow = (bits >> ARROW_SHIFT) & 7;
    mirror_pole = (bits & POLE_RAISED)     ? MIRROR_POLE_RAISED
                  : (bits & POLE_ON_FLOOR) ? MIRROR_POLE_RESTING
                                           : MIRROR_POLE_DOWN;
    mirror_pine_open = (bits & PINE_OPEN) != 0;
}

const StorySights zork3_sights = {
    .phrases = phrases, .phrase_count = sizeof(phrases) / sizeof(*phrases),
    .reset = zork3_reset, .watches = zork3_watches, .observe = zork3_observe,
    .save = zork3_save, .restore = zork3_restore,
};

uint8_t zork3_vista(void) { return vista; }
uint8_t zork3_parapet_dial(void) { return parapet_dial; }
uint8_t zork3_mirror_arrow(void) { return mirror_arrow; }
uint8_t zork3_mirror_pole(void) { return mirror_pole; }
bool zork3_mirror_pine_open(void) { return mirror_pine_open; }
