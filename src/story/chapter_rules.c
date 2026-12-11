#include "chapter_rules.h"
#include "../room_art.h"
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
        .music = zork1_music,
        .travel = &zork1_travel,
        .art = &zork1_room_art,
        .sounds = &zork1_sounds,
    },
    {
        .next_steps = zork2_next_steps,
        .award_before_turn = zork2_award_before_turn,
        .award_turn = zork2_award_turn,
        .award_hinted = zork2_award_hinted,
        .music = zork2_music,
        .travel = &zork2_travel,
        .art = &zork2_room_art,
        .sounds = &zork2_sounds,
    },
    {
        .next_steps = zork3_next_steps,
        .award_before_turn = zork3_award_before_turn,
        .award_turn = zork3_award_turn,
        .award_hinted = zork3_award_hinted,
        .music = zork3_music,
        .travel = &zork3_travel,
        .art = &zork3_room_art,
        .sounds = &zork3_sounds,
    },
};
