#ifndef TRANSCRIPT_REPLAY_H
#define TRANSCRIPT_REPLAY_H

// The transcript replay test plays each story's winning route through the
// interpreter and checks every logged entry, then audits the menus, scene boxes
// and parser targets along the way. harness.c holds the story and its replies,
// menus.c the action menu audits, scenes.c the scene and parser audits,
// profiles.c the saved checkpoint audits, and main.c runs the routes.

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "transcript_codec.h"
#include "zmachine.h"
#include "chapter.h"
#include "interaction.h"
#include "../reference_filter.h"
#include "room_visuals.h"
#include "save.h"
#include "visual_state.h"
#include "qa_hooks.h"
#include "story/zork1/rules.h"
#include "story/zork3/rules.h"

enum {
    REPLAY_REPLY_SIZE = 512,
    STORY_CAPACITY = 96 * 1024,
    RESPONSE_CAPACITY = 32768,
    ENTRY_CAPACITY = 65536,
    RAW_TRANSCRIPT_CAPACITY = 128 * 1024,
    ROUTE_ENTRY_LIMIT = 1024,
    TRANSCRIPT_CAPACITY = 24 * 1024,
    QA_CHAPTERS = 3
};

enum { QA_BOAT, QA_BUCKET, QA_BASKET, QA_SPECIAL_VEHICLE, QA_VEHICLE_TYPES };

// harness.c: the story, its replies, and the platform the interpreter runs on.
extern uint8_t story[STORY_CAPACITY];
extern char replay_response[RESPONSE_CAPACITY];
extern unsigned replay_response_size;
extern unsigned chapter, seed;
extern bool replay_response_overflow;
extern const ZPlatform platform;
void response_reset(void);
void response_trim(void);
// Test-only story edits for visiting rooms the winning routes never reach.
void poke_global(unsigned number, uint16_t value);
typedef struct {
    uint8_t parent, sibling, previous_sibling;
    bool moved;
} QAPlayerLocation;
QAPlayerLocation qa_place_player_in_room(unsigned room);
void qa_restore_player_location(QAPlayerLocation location);
bool object_is_room(unsigned id);

// menus.c: action menu audits.
extern bool qa_action_menu_checked[QA_CHAPTERS][256][512];
extern bool qa_carried_action_menu_checked[QA_CHAPTERS][256][512];
extern FILE *qa_action_profile_output;
extern bool qa_profile_vertical_routes;
void audit_default_action_menu(unsigned room_id, unsigned object, bool carried);
void audit_saved_action_menu(unsigned room_id, unsigned object, bool carried);
void audit_enter_exit_menu(unsigned object);
void audit_inout_object(unsigned room_id, unsigned object);
void audit_room_inout(unsigned room_id, const Targets *targets);
void audit_opening_action_family(unsigned room_id, unsigned object, bool carried);
void audit_climb_action_family(unsigned room_id, unsigned object);
void report_menu_audits(void);

// scenes.c: scene box, parser target and visibility audits.
void audit_scene_target_boxes(void);
void audit_dropped_item_box(const Targets *previous_carried);
void audit_all_room_parser_targets(void);
void audit_offroute_zork2_scenes(void);
void report_scene_audits(void);

// profiles.c: audits that restore saved checkpoints.
void audit_gallery_profile_gaps(unsigned game);
void audit_gallery_save_profiles(unsigned game);
void audit_gallery_action_variants(unsigned game);
void audit_zork1_profile_branches(void);
void audit_damaged_equipment_profiles(unsigned game);
void audit_balloon_wreck_profile(void);
void audit_submerged_equipment_profiles(void);
void audit_zork3_puzzle_and_vial_profiles(void);

#endif
