#ifndef ZORK_STORY_ZORK1_RULES_H
#define ZORK_STORY_ZORK1_RULES_H

#include "../chapter_rules.h"

// Zork I's entries in chapter_rules.
void zork1_next_steps(NextStepList *list, unsigned player);
void zork1_award_before_turn(unsigned player_parent);
void zork1_award_turn(const AwardTurn *turn, uint8_t visited[VISITED_BYTES]);
bool zork1_award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned room);
AudioTrack zork1_music(unsigned room, bool dark);
extern const StoryHints zork1_hints;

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

// Zork I's travel helpers (travel.c), for its own rules and the tests.
bool stream_boat_instruction(unsigned chapter, unsigned room, unsigned direction);
bool river_drift(unsigned chapter, unsigned from, unsigned to);
bool requires_boat(unsigned chapter, unsigned from, unsigned to);
bool boat_occupied_at(unsigned room);
bool trapdoor_open(void);
unsigned trapdoor_direction(unsigned chapter, unsigned from, unsigned to);
unsigned trapdoor_shut_behind(unsigned chapter, unsigned from, unsigned to);
bool river_current(unsigned chapter, unsigned to, const char *response);
unsigned rainbow_exit(unsigned room, unsigned direction);
bool dome_descent(unsigned chapter, unsigned room, unsigned direction);
bool altar_descent(unsigned chapter, unsigned room, unsigned direction);
unsigned zork1_maze_descent(unsigned chapter, unsigned room, unsigned direction);
bool zork1_mirror_crossing(unsigned chapter, unsigned from, unsigned to);
bool dome_rope_available(unsigned chapter);

extern const TravelRules zork1_travel;
extern const struct RoomArt zork1_room_art;

#endif
