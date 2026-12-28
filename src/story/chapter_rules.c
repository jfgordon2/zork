#include "chapter_rules.h"
#include "zork1/ids.h"
#include "zork2/ids.h"
#include "zork3/ids.h"
#include "../room_art.h"
#include "screens.h"
#include "sounds.h"
#include "zork1/rules.h"
#include "zork2/rules.h"
#include "zork3/rules.h"
#include "../zmachine.h"

const ChapterRules chapter_rules[CHAPTERS] = {
    [CHAPTER_ZORK1] = {
        .next_steps = zork1_next_steps,
        .turn_events = zork1_turn_events,
        .dead_end = zork1_dead_end,
        .award_before_turn = zork1_award_before_turn,
        .award_turn = zork1_award_turn,
        .award_hinted = zork1_award_hinted,
        .award_status = zork1_award_status,
        .music = zork1_music,
        .hints = &zork1_hints,
        .objectives = &zork1_objectives,
        .travel = &zork1_travel,
        .art = &zork1_room_art,
        .sounds = &zork1_sounds,
        .screens = &zork1_screens,
        .direct_object = ZORK1_DIRECT_OBJECT,
        .clue_found = zork1_clue_found,
        .word_hidden = zork1_word_hidden,
        .lantern = ZORK1_BRASS_LANTERN, .lantern_turns = 385,
        .matchbook = ZORK1_MATCHBOOK, .match_count = ZORK1_MATCH_COUNT,
        .candles = ZORK1_CANDLES, .candle_turns = ZORK1_CANDLE_TURNS,
        .candle_turns_remaining = zork1_candle_turns_remaining,
        .sees_in_darkness = zork1_player_is_ghost,
        .glowing_sword = true,
    },
    [CHAPTER_ZORK2] = {
        .next_steps = zork2_next_steps,
        .turn_events = zork2_turn_events,
        .dead_end = zork2_dead_end,
        .award_before_turn = zork2_award_before_turn,
        .award_turn = zork2_award_turn,
        .award_hinted = zork2_award_hinted,
        .music = zork2_music,
        .hints = &zork2_hints,
        .objectives = &zork2_objectives,
        .travel = &zork2_travel,
        .art = &zork2_room_art,
        .sounds = &zork2_sounds,
        .screens = &zork2_screens,
        .direct_object = ZORK2_DIRECT_OBJECT,
        .learn_spells = zork2_learn_spells,
        .known_spells = zork2_wizard_spells,
        .spell_names = zork2_spell_names,
        .spell_count = ZORK2_SPELL_COUNT,
        .distant_targets = zork2_distant_targets,
        .command_alias = zork2_command_alias,
        .lantern = ZORK2_LAMP, .lantern_turns = 650,
        .matchbook = ZORK2_MATCHBOOK, .match_count = ZORK2_MATCH_COUNT,
        .sees_in_darkness = zork2_player_always_lit,
        .glowing_sword = true,
    },
    [CHAPTER_ZORK3] = {
        .next_steps = zork3_next_steps,
        .turn_events = zork3_turn_events,
        .dead_end = zork3_dead_end,
        .award_before_turn = zork3_award_before_turn,
        .award_turn = zork3_award_turn,
        .award_hinted = zork3_award_hinted,
        .music = zork3_music,
        .hints = &zork3_hints,
        .objectives = &zork3_objectives,
        .travel = &zork3_travel,
        .art = &zork3_room_art,
        .sounds = &zork3_sounds,
        .screens = &zork3_screens,
        .direct_object = ZORK3_DIRECT_OBJECT,
        .puzzle_room = ZORK3_ROYAL_PUZZLE_ROOM,
        .lantern = ZORK3_LAMP_126, .lantern_turns = 650,
    },
};

unsigned matches_remaining(unsigned chapter) {
    unsigned global = chapter < CHAPTERS ? chapter_rules[chapter].match_count : 0;
    unsigned count = global ? z_global(global) : 0;
    return count ? count - 1 : 0;
}

unsigned candle_turns_remaining(unsigned chapter) {
    return chapter < CHAPTERS && chapter_rules[chapter].candle_turns_remaining
        ? chapter_rules[chapter].candle_turns_remaining() : 0;
}

bool sees_in_darkness(unsigned chapter) {
    return chapter < CHAPTERS && chapter_rules[chapter].sees_in_darkness &&
           chapter_rules[chapter].sees_in_darkness();
}
