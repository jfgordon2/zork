#include "rules.h"
#include "../sights.h"
#include "../../text.h"

// What Zork III's text shows: the view the Scenic Vista's indicator names,
// where the Parapet's dial points, and the mirror box's compass arrow, pole
// and pine door.

static uint8_t vista, parapet_dial, mirror_arrow;
static bool mirror_pole_raised, mirror_pine_open;

static void zork3_reset(void) {
    vista = VISTA_UNKNOWN;
    parapet_dial = 1;
    mirror_arrow = 6; // The introductory description points west.
    mirror_pole_raised = false;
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

static void zork3_observe(unsigned room, const char *line) {
    if (room == ZORK3_SCENIC_VISTA) {
        uint8_t state = roman_after(line, "reads \"");
        if (state == VISTA_UNKNOWN) state = roman_after(line, "changes to \"");
        if (state != VISTA_UNKNOWN) vista = state;
    } else if (room == ZORK3_PARAPET) {
        const char *markers[] = {"dial now points to ", "indicator points to the number "};
        for (unsigned m = 0; m < sizeof(markers) / sizeof(markers[0]); m++) {
            for (const char *p = line; *p; p++) {
                unsigned i = 0;
                while (markers[m][i] && p[i] == markers[m][i]) i++;
                if (!markers[m][i] && p[i] >= '1' && p[i] <= '8') parapet_dial = p[i] - '0';
            }
        }
    } else {
        mirror_arrow = direction_after(line, "arrow on the compass rose now indicates ");
        mirror_arrow = direction_after(line, "arrow and T-bar are pointing ");
        if (text_has(line, "pole is now slightly above the floor")) mirror_pole_raised = true;
        if (text_has(line, "pole is lowered into the channel")) mirror_pole_raised = false;
        if (text_has(line, "pine wall swings open")) mirror_pine_open = true;
        if (text_has(line, "as you leave, the door swings shut")) mirror_pine_open = false;
    }
}

// The dial (1 to 8) takes bits 0-2 and the vista bits 3-5. Saves from before
// the dial was kept leave bits 0-2 clear, which reads as 1, where it starts.
static uint8_t zork3_save(void) { return ((parapet_dial - 1) & 7) | ((vista & 7) << 3); }

static void zork3_restore(uint8_t bits) {
    parapet_dial = (bits & 7) + 1;
    uint8_t saved_vista = (bits >> 3) & 7;
    if (saved_vista <= VISTA_IV) vista = saved_vista;
}

// The mirror box: the arrow in bits 0-2, then the pole and the pine door.
static uint32_t zork3_save_tail(void) {
    return (mirror_arrow & 7u) | (mirror_pole_raised ? 8u : 0) | (mirror_pine_open ? 16u : 0);
}

static void zork3_restore_tail(uint32_t tail) {
    mirror_arrow = tail & 7;
    mirror_pole_raised = (tail & 8) != 0;
    mirror_pine_open = (tail & 16) != 0;
}

const StorySights zork3_sights = {
    .reset = zork3_reset, .watches = zork3_watches, .observe = zork3_observe,
    .save = zork3_save, .restore = zork3_restore,
    .save_tail = zork3_save_tail, .restore_tail = zork3_restore_tail,
};

uint8_t zork3_vista(void) { return vista; }
uint8_t zork3_parapet_dial(void) { return parapet_dial; }
uint8_t zork3_mirror_arrow(void) { return mirror_arrow; }
bool zork3_mirror_pole_raised(void) { return mirror_pole_raised; }
bool zork3_mirror_pine_open(void) { return mirror_pine_open; }
