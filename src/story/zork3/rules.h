#ifndef ZORK_STORY_ZORK3_RULES_H
#define ZORK_STORY_ZORK3_RULES_H

#include "../chapter_rules.h"

// Zork III's entries in chapter_rules.
void zork3_next_steps(NextStepList *list, unsigned player);
void zork3_award_before_turn(unsigned player_parent);
void zork3_award_turn(const AwardTurn *turn, uint8_t visited[VISITED_BYTES]);
bool zork3_award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned room);
AudioTrack zork3_music(unsigned room, bool dark);
extern const StoryHints zork3_hints;

extern const TravelRules zork3_travel;
extern const struct RoomArt zork3_room_art;

#endif
