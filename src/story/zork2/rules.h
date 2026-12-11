#ifndef ZORK_STORY_ZORK2_RULES_H
#define ZORK_STORY_ZORK2_RULES_H

#include "../chapter_rules.h"

// Zork II's entries in chapter_rules.
void zork2_next_steps(NextStepList *list, unsigned player);
void zork2_award_before_turn(unsigned player_parent);
void zork2_award_turn(const AwardTurn *turn, uint8_t visited[VISITED_BYTES]);
bool zork2_award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned room);
AudioTrack zork2_music(unsigned room, bool dark);
extern const StoryHints zork2_hints;

// The Wizard's spells the player can overhear, and the demon's faraway fetches.
enum { ZORK2_SPELL_COUNT = 12 };
extern const char *const zork2_spell_names[ZORK2_SPELL_COUNT];
void zork2_learn_spells(const char *response);
unsigned zork2_distant_targets(unsigned room, unsigned object, const uint8_t visited[VISITED_BYTES], uint16_t ids[4]);

// Zork II's travel helpers (travel.c), for its own rules and the tests.
bool carousel_room(unsigned chapter, unsigned room);
bool carousel_stopped(unsigned chapter);
bool bank_teller_connection(unsigned chapter, unsigned from, unsigned to);
bool balloon_flight_room(unsigned room);
bool cage_transfer(unsigned chapter, unsigned from, unsigned to);
bool volcano_escape(unsigned chapter, unsigned from, unsigned to);
bool bank_portal(unsigned chapter, unsigned from, unsigned to);
bool banker_escort(unsigned chapter, unsigned from, unsigned to);

extern const TravelRules zork2_travel;
extern const struct RoomArt zork2_room_art;

#endif
