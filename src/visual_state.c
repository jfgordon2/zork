#include "visual_state.h"
#include "text.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"
#include <stdbool.h>

static uint8_t quarters;
static uint8_t vista;
static uint8_t parapet_dial;
static uint8_t mirror_arrow;
static bool mirror_pole_raised, mirror_pine_open;
static bool mist_view_dark;
static bool troll_disappeared;
static bool cyclops_clue_read;
static uint16_t wizard_spells;
static char line[192];
static unsigned used;

void visual_state_reset(void) {
    quarters = QUARTERS_UNKNOWN;
    vista = VISTA_UNKNOWN;
    parapet_dial = 1;
    mirror_arrow = 6; // The introductory description points west.
    mirror_pole_raised = false;
    mirror_pine_open = false;
    mist_view_dark = false;
    troll_disappeared = false;
    cyclops_clue_read = false;
    wizard_spells = 0;
    used = 0;
    line[0] = 0;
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

// The rooms whose descriptions carry state the pictures show, and which story each is in.
typedef enum { WATCH_NONE, WATCH_QUARTERS, WATCH_MIST, WATCH_TROLL, WATCH_VISTA, WATCH_MIRROR, WATCH_PARAPET } Watch;
static const struct { uint8_t chapter, room, watch; } watched_rooms[] = {
    {0, ZORK1_TROLL_ROOM, WATCH_TROLL},
    {1, ZORK2_WIZARDS_QUARTERS, WATCH_QUARTERS},
    {1, ZORK2_ROOM_OF_RED_MIST, WATCH_MIST},
    {2, ZORK3_SCENIC_VISTA, WATCH_VISTA},
    {2, ZORK3_MIRROR_INTERIOR, WATCH_MIRROR},
    {2, ZORK3_PARAPET, WATCH_PARAPET},
};

static Watch watched_room(unsigned chapter, unsigned room) {
    for (unsigned i = 0; i < sizeof(watched_rooms) / sizeof(*watched_rooms); i++)
        if (watched_rooms[i].chapter == chapter && watched_rooms[i].room == room) return watched_rooms[i].watch;
    return WATCH_NONE;
}

void visual_state_observe(unsigned chapter, unsigned room, const char *text, size_t size) {
    Watch watch = watched_room(chapter, room);
    if (watch == WATCH_NONE) {
        used = 0;
        line[0] = 0;
        return;
    }
    // Story output can arrive one character at a time. Match its actual description,
    // rather than consuming another random number or guessing from the next RNG state.
    for (size_t i = 0; i < size; i++) {
        if (text[i] == '\n' || text[i] == '\r') { used = 0; line[0] = 0; continue; }
        if (used + 1 == sizeof(line)) {
            unsigned keep = used / 2;
            for (unsigned j = 0; j < keep; j++) line[j] = line[j + used - keep];
            used = keep;
        }
        line[used++] = text[i];
        line[used] = 0;
        if (watch == WATCH_QUARTERS) {
            if (text_has(line, "furs and old bones")) quarters = QUARTERS_CAVE;
            else if (text_has(line, "Louis XIV")) quarters = QUARTERS_LOUIS;
            else if (text_has(line, "bunk beds")) quarters = QUARTERS_BUNKS;
            else if (text_has(line, "hammock")) quarters = QUARTERS_HAMMOCK;
            else if (text_has(line, "monkish")) quarters = QUARTERS_AUSTERE;
            else if (text_has(line, "seraglio")) quarters = QUARTERS_ARABIAN;
            else if (text_has(line, "control deck of a spaceship")) quarters = QUARTERS_SPACESHIP;
            else if (text_has(line, "delicate and wispy cloud-stuffs")) quarters = QUARTERS_CLOUDS;
            else if (text_has(line, "The room is ")) quarters = QUARTERS_CAVE;
        } else if (watch == WATCH_MIST) {
            if (text_has(line, "You see only darkness.")) mist_view_dark = true;
            else if (text_has(line, "You see a small room with a sign")) mist_view_dark = false;
        } else if (watch == WATCH_TROLL) {
            if (text_has(line, "carcass has disappeared.")) troll_disappeared = true;
        } else if (watch == WATCH_VISTA) {
            uint8_t state = roman_after(line, "reads \"");
            if (state == VISTA_UNKNOWN) state = roman_after(line, "changes to \"");
            if (state != VISTA_UNKNOWN) vista = state;
        } else if (watch == WATCH_PARAPET) {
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
}

uint8_t visual_state_save(void) {
    // Zork II never uses the Zork III vista bits. Mark clouds with bit 3
    // alongside the spaceship code so old saves retain their existing looks.
    if (quarters == QUARTERS_CLOUDS) return QUARTERS_SPACESHIP | 0x08 | (mist_view_dark ? 0x40 : 0);
    return (quarters & 7) | ((vista & 7) << 3) | (mist_view_dark ? 0x40 : 0) |
           (troll_disappeared ? 0x80 : 0);
}

void visual_state_restore(uint8_t saved) {
    visual_state_reset();
    uint8_t saved_quarters = saved & 7;
    uint8_t saved_vista = (saved >> 3) & 7;
    quarters = saved_quarters;
    if (saved_quarters == QUARTERS_SPACESHIP && saved_vista == VISTA_I) quarters = QUARTERS_CLOUDS;
    else if (saved_vista <= VISTA_IV) vista = saved_vista;
    mist_view_dark = (saved & 0x40) != 0;
    troll_disappeared = (saved & 0x80) != 0;
}

uint8_t visual_state_quarters(void) { return quarters; }
uint8_t visual_state_vista(void) { return vista; }
uint8_t visual_state_parapet_dial(void) { return parapet_dial; }
uint8_t visual_state_mirror_arrow(void) { return mirror_arrow; }
bool visual_state_mirror_pole_raised(void) { return mirror_pole_raised; }
bool visual_state_mirror_pine_open(void) { return mirror_pine_open; }
bool visual_state_mist_view_dark(void) { return mist_view_dark; }
bool visual_state_troll_disappeared(void) { return troll_disappeared; }
bool visual_state_cyclops_clue_read(void) { return cyclops_clue_read; }
void visual_state_mark_cyclops_clue_read(void) { cyclops_clue_read = true; }
uint16_t visual_state_wizard_spells(void) { return wizard_spells; }
void visual_state_restore_wizard_spells(uint16_t spells) { wizard_spells = spells; }

void visual_state_restore_z3(uint8_t dial, uint8_t arrow, bool pole_raised, bool pine_open) {
    if (dial >= 1 && dial <= 8) parapet_dial = dial;
    if (arrow < 8) mirror_arrow = arrow;
    mirror_pole_raised = pole_raised;
    mirror_pine_open = pine_open;
}
