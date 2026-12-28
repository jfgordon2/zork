#ifndef ZORK_STORY_ZORK1_RULES_H
#define ZORK_STORY_ZORK1_RULES_H

#include "../chapter_rules.h"
#include "ids.h"

unsigned zork1_turn_events(unsigned before, unsigned after, const char *response);
const char *zork1_dead_end(uint64_t *seen, uint64_t alerted, uint64_t *kind);
bool zork1_thief_has_needed(void);

// Zork I's entries in chapter_rules.
void zork1_next_steps(NextStepList *list, unsigned player);
void zork1_award_before_turn(unsigned player_parent);
void zork1_award_turn(const AwardTurn *turn, const uint8_t visited[VISITED_BYTES], uint8_t *notes);
bool zork1_award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned notes, unsigned room);
AudioTrack zork1_music(unsigned room, bool dark);
extern const StoryHints zork1_hints;
extern const StoryObjectives zork1_objectives;

// Story state the scenes, screens, sounds and awards read (scene.c).
bool zork1_barrow_finished(void);
bool zork1_villain_unconscious(unsigned object);
// What Zork I's text has shown (sights.c): the troll's body vanishing, and the
// altar's commandment, which reveals the cyclops's name.
bool zork1_troll_disappeared(void);
bool zork1_songbird_visible(void);
void zork1_show_songbird(bool visible);
bool zork1_cyclops_clue_read(void);
void zork1_mark_cyclops_clue_read(void);

// Zork I's milestones in award_attempt (bit 0 is ATTEMPT_TYPED_COMMAND).
enum { Z1_RETURNED_TO_HADES_GATE = 2, Z1_SAW_CANARY = 4 };
// The trophy case must hold this many treasures before The Full Collection
// shows in the list; Out of the Maze needs this many maze rooms seen.
enum { ZORK1_FULL_COLLECTION_HINT = 10, MAZE_ROOMS_TO_ESCAPE = 5 };
// How many treasures fill the trophy case.
enum { ZORK1_TREASURE_COUNT = 19 };
// The status an unearned award shows once its clue is read, or NULL.
const char *zork1_award_status(unsigned id);

// Zork I rooms and treasures some awards look for.
bool award_maze(unsigned room);
unsigned award_maze_rooms_seen(const uint8_t visited[VISITED_BYTES]);
// Zork I treasures, and how many are in the trophy case now.
bool award_zork1_treasure(unsigned object);
unsigned award_case_treasures(void);

// The score just before the current command, which tells the trophy case's
// awards and sound that a treasure scored.
uint16_t zork1_trophy_score_before(void);
// The cyclops's name stays hidden until the altar's commandment is read.
bool zork1_clue_found(const char *response);
bool zork1_word_hidden(const char *word);

// Zork I's clocks and flags (clocks.c).
unsigned zork1_candle_turns_remaining(void);
bool zork1_player_is_ghost(void);
// The Thief will attack when the player next enters the Treasure Room.
bool zork1_treasure_room_thief_attack(void);

// Zork I's travel helpers (travel.c), for its own rules and the tests.
bool river_drift(unsigned chapter, unsigned from, unsigned to);
// LAUNCH from a shore onto the water it leads to.
bool boat_launch(unsigned chapter, unsigned from, unsigned to);
bool boat_occupied_at(unsigned room);
bool trapdoor_open(void);
bool dome_descent(unsigned chapter, unsigned room, unsigned direction);
bool altar_descent(unsigned chapter, unsigned room, unsigned direction);
unsigned zork1_maze_descent(unsigned chapter, unsigned room, unsigned direction);
bool zork1_mirror_crossing(unsigned chapter, unsigned from, unsigned to);
bool dome_rope_available(unsigned chapter);
// Whether everything the player carries fits through the drafty squeeze.
bool zork1_drafty_squeeze_fits(void);

// The Paths warnings the story shows.
extern const char flood_warning[];

extern const TravelRules zork1_travel;
extern const struct RoomArt zork1_room_art;

#endif
