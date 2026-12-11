#ifndef ZORK_STORY_ZORK2_RULES_H
#define ZORK_STORY_ZORK2_RULES_H

#include "../chapter_rules.h"

// Zork II's entries in chapter_rules.
void zork2_next_steps(NextStepList *list, unsigned player);
void zork2_award_before_turn(unsigned player_parent);
void zork2_award_turn(const AwardTurn *turn, uint8_t visited[VISITED_BYTES]);
bool zork2_award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned room);
AudioTrack zork2_music(unsigned room, bool dark);

extern const TravelRules zork2_travel;
extern const struct RoomArt zork2_room_art;

#endif
