#include "chapter_rules.h"
#include "zork1/rules.h"
#include "zork2/rules.h"
#include "zork3/rules.h"

const ChapterRules chapter_rules[CHAPTERS] = {
    {zork1_next_steps, zork1_award_before_turn, zork1_award_turn, zork1_award_hinted, zork1_music,
     &zork1_travel},
    {zork2_next_steps, zork2_award_before_turn, zork2_award_turn, zork2_award_hinted, zork2_music,
     &zork2_travel},
    {zork3_next_steps, zork3_award_before_turn, zork3_award_turn, zork3_award_hinted, zork3_music,
     &zork3_travel},
};
