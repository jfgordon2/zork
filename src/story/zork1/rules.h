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

extern const TravelRules zork1_travel;
extern const struct RoomArt zork1_room_art;

#endif
