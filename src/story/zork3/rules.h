#ifndef ZORK_STORY_ZORK3_RULES_H
#define ZORK_STORY_ZORK3_RULES_H

#include "../chapter_rules.h"

unsigned zork3_turn_events(unsigned before, unsigned after, const char *response);
const char *zork3_dead_end(uint64_t *seen, uint64_t alerted, uint64_t *kind);
// The grue repellent's spray still keeps grues away.
bool zork3_repellent_working(void);

// Zork III's entries in chapter_rules.
void zork3_next_steps(NextStepList *list, unsigned player);
void zork3_award_before_turn(unsigned player_parent);
void zork3_award_turn(const AwardTurn *turn, const uint8_t visited[VISITED_BYTES], uint8_t *notes);
bool zork3_award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned notes, unsigned room);
AudioTrack zork3_music(unsigned room, bool dark);
extern const StoryHints zork3_hints;
extern const StoryObjectives zork3_objectives;

// Story state the scenes, actions, art, sounds and paths read (scene.c).
bool zork3_mirror_panel_open(void);
// What stands at the north end of a mirror hallway: nothing, or a side of the mirror box.
typedef enum { HALL_CLEAR, HALL_MIRROR, HALL_PANEL_OPEN, HALL_WOODEN_WALL } HallView;
HallView zork3_hall_view(unsigned here);
bool zork3_great_door_cleft_open(void);
bool zork3_figure_defenseless(void);
bool zork3_cliff_man_visible(void);
bool zork3_cliff_rope_lowered(void);
// The rope from the cliff top is tied to the chest still on the ledge.
bool zork3_chest_tied(void);
// The man at the cliff has come and left for good (turns.c).
bool zork3_cliff_man_gone(void);

// Zork III's milestones in award_attempt (bit 0 is ATTEMPT_TYPED_COMMAND).
enum {
    Z3_ERA_776 = 2, Z3_ERA_947 = 4, Z3_ERA_948 = 8, Z3_ROTATED_WITH_POLE = 16, Z3_EXITED_MIRROR = 32,
    Z3_ALL_ERAS = Z3_ERA_776 | Z3_ERA_947 | Z3_ERA_948
};

// Zork III's museum in each of its three years, and the rooms each year uses.
typedef struct {
    uint16_t year;
    uint8_t entrance, technology, jewel, puzzle_entrance, side_room;
} MuseumEra;
enum { MUSEUM_ERA_COUNT = 3 };
extern const MuseumEra museum_eras[MUSEUM_ERA_COUNT];

// What Zork III's text has shown (sights.c): the view the Scenic Vista's
// indicator names, the Parapet dial (1 to 8), and the mirror box's compass
// arrow (0 for north, clockwise), pole and pine door.
enum { VISTA_UNKNOWN, VISTA_I, VISTA_II, VISTA_III, VISTA_IV };
// The short pole: down in the stone hole or channel (the box can't turn),
// resting on the floor (it can), or raised slightly above the floor.
enum { MIRROR_POLE_DOWN, MIRROR_POLE_RESTING, MIRROR_POLE_RAISED };
uint8_t zork3_vista(void);
uint8_t zork3_parapet_dial(void);
uint8_t zork3_mirror_arrow(void);
uint8_t zork3_mirror_pole(void);
bool zork3_mirror_pine_open(void);

// Zork III's clocks (clocks.c).
unsigned zork3_lake_air_turns_remaining(void);
unsigned zork3_guardian_protection_turns_remaining(void);
bool zork3_lake_roc_pending(void);
// Turns before the Scenic Vista takes the player back to it.
unsigned zork3_vista_return_turns_remaining(void);

// Zork III's travel helpers (travel.c), for its own rules and the tests.
bool museum_time_jump(unsigned chapter, unsigned from, unsigned to);
bool scenic_vista_return_edge(unsigned chapter, const GraphEdge *edge);
bool cliff_rope_lift(unsigned chapter, unsigned from, unsigned to);
bool rotating_prison_cell(unsigned room);
bool prison_rotation(unsigned chapter, unsigned from, unsigned to);
bool dungeon_admission(unsigned chapter, unsigned from, unsigned to);
unsigned scenic_vista_turns_remaining(unsigned chapter, unsigned room);

// The Paths warnings the story shows.
extern const char low_air_warning[], vista_return_warning[];

extern const TravelRules zork3_travel;
extern const struct RoomArt zork3_room_art;

#endif
