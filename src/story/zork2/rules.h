#ifndef ZORK_STORY_ZORK2_RULES_H
#define ZORK_STORY_ZORK2_RULES_H

#include "../chapter_rules.h"
#include "ids.h"

unsigned zork2_turn_events(unsigned before, unsigned after, const char *response);
const char *zork2_dead_end(uint64_t *seen, uint64_t alerted, uint64_t *kind);
// Turns until the bank's curtain door closes on the Small Room, until the gnome
// of Zurich arrives once it has, and until he leaves; 0 for each not pending.
unsigned zork2_curtain_turns_remaining(void);
bool zork2_gnome_coming(void);
unsigned zork2_gnome_turns_remaining(void);

// Zork II's entries in chapter_rules.
void zork2_next_steps(NextStepList *list, unsigned player);
void zork2_award_before_turn(unsigned player_parent);
void zork2_award_turn(const AwardTurn *turn, const uint8_t visited[VISITED_BYTES], uint8_t *notes);
bool zork2_award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned notes, unsigned room);
AudioTrack zork2_music(unsigned room, bool dark);
extern const StoryHints zork2_hints;
extern const StoryObjectives zork2_objectives;

// Story state the scenes, screens, sounds and paths read (scene.c).
bool zork2_fuse_burning(void);
bool zork2_volcano_escape_open(void);

// Zork II's milestones in award_attempt (bit 0 is ATTEMPT_TYPED_COMMAND).
// The demon grants a wish once given this many treasures.
enum { ZORK2_DEMON_GIFTS_NEEDED = 10 };

enum { Z2_CAGE_FREED = 2, Z2_SHRUNK = 4, Z2_BUCKET_UP = 8, Z2_BALLOON_LANDED = 16, Z2_MET_DEMON = 32 };

// The Wizard's spells the player can overhear, and the demon's faraway fetches.
enum { ZORK2_SPELL_COUNT = 12 };
extern const char *const zork2_spell_names[ZORK2_SPELL_COUNT];
void zork2_learn_spells(const char *response);
// Turning the rusty key in the oak door's lock, or locking and unlocking the
// keyhole with it, in the words the story takes.
bool zork2_command_alias(const char *line, char *out, unsigned capacity);
unsigned zork2_distant_targets(unsigned room, unsigned object, const uint8_t visited[VISITED_BYTES], uint16_t ids[4]);

// What Zork II's text has shown (sights.c): the look of the Wizard's
// quarters, whether the Room of Red Mist's view is dark, and the spells the
// player overheard, one bit each in spell_names order.
enum { QUARTERS_UNKNOWN, QUARTERS_CAVE, QUARTERS_LOUIS, QUARTERS_BUNKS,
       QUARTERS_HAMMOCK, QUARTERS_AUSTERE, QUARTERS_ARABIAN, QUARTERS_SPACESHIP,
       QUARTERS_CLOUDS };
uint8_t zork2_quarters(void);
bool zork2_mist_view_dark(void);
uint16_t zork2_wizard_spells(void);
void zork2_set_wizard_spells(uint16_t spells);

// Zork II's clocks and flags (clocks.c).
bool zork2_player_always_lit(void);
unsigned zork2_dusty_room_collapse_turns_remaining(void);
bool zork2_wide_ledge_collapse_pending(void);

// The volcano's ledges (turns.c), which only the balloon reaches: whether a
// treasure the demon needs waits on a ledge or in the room behind it, and
// whether a player there without the balloon can still win.
bool zork2_treasure_waits(unsigned ledge, unsigned player);
bool zork2_can_win_stranded(unsigned ledge, unsigned player);

// Zork II's travel helpers (travel.c), for its own rules and the tests.
bool carousel_stopped(unsigned chapter);
bool balloon_flight_room(unsigned room);
bool cage_transfer(unsigned chapter, unsigned from, unsigned to);
bool bank_portal(unsigned chapter, unsigned from, unsigned to);
bool banker_escort(unsigned chapter, unsigned from, unsigned to);

// The Paths warnings the story shows.
extern const char wide_ledge_warning_text[];

extern const TravelRules zork2_travel;
extern const struct RoomArt zork2_room_art;

#endif
