#include "chapter_rules.h"
#include "../room_art.h"
#include "screens.h"
#include "sounds.h"
#include "zork1/rules.h"
#include "zork2/rules.h"
#include "zork3/rules.h"

const ChapterRules chapter_rules[CHAPTERS] = {
    {
        .next_steps = zork1_next_steps,
        .award_before_turn = zork1_award_before_turn,
        .award_turn = zork1_award_turn,
        .award_hinted = zork1_award_hinted,
        .award_status = zork1_award_status,
        .music = zork1_music,
        .hints = &zork1_hints,
        .travel = &zork1_travel,
        .art = &zork1_room_art,
        .sounds = &zork1_sounds,
        .screens = &zork1_screens,
        .clue_found = zork1_clue_found,
        .word_hidden = zork1_word_hidden,
        .lantern = ZORK1_BRASS_LANTERN, .lantern_turns = 385,
        .matchbook = ZORK1_MATCHBOOK, .match_count = ZORK1_MATCH_COUNT,
        .candles = ZORK1_CANDLES, .candle_turns = ZORK1_CANDLE_TURNS,
        .glowing_sword = true,
    },
    {
        .next_steps = zork2_next_steps,
        .award_before_turn = zork2_award_before_turn,
        .award_turn = zork2_award_turn,
        .award_hinted = zork2_award_hinted,
        .music = zork2_music,
        .hints = &zork2_hints,
        .travel = &zork2_travel,
        .art = &zork2_room_art,
        .sounds = &zork2_sounds,
        .screens = &zork2_screens,
        .learn_spells = zork2_learn_spells,
        .spell_names = zork2_spell_names,
        .spell_count = ZORK2_SPELL_COUNT,
        .distant_targets = zork2_distant_targets,
        .lantern = ZORK2_LAMP, .lantern_turns = 650,
        .matchbook = ZORK2_MATCHBOOK, .match_count = ZORK2_MATCH_COUNT,
        .glowing_sword = true,
    },
    {
        .next_steps = zork3_next_steps,
        .award_before_turn = zork3_award_before_turn,
        .award_turn = zork3_award_turn,
        .award_hinted = zork3_award_hinted,
        .music = zork3_music,
        .hints = &zork3_hints,
        .travel = &zork3_travel,
        .art = &zork3_room_art,
        .sounds = &zork3_sounds,
        .screens = &zork3_screens,
        .puzzle_room = ZORK3_ROYAL_PUZZLE_ROOM,
        .lantern = ZORK3_LAMP_126, .lantern_turns = 650,
        .trilogy_won = "Your potential is",
    },
};
