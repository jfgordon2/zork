#include "transcript_replay.h"

#include <glob.h>

static void restore_profile_checkpoint(unsigned game, const char *path) {
    static uint8_t sram[SRAM_SIZE];
    FILE *save = fopen(path, "rb");
    assert(save && fread(sram, 1, sizeof(sram), save) == sizeof(sram));
    assert(fgetc(save) == EOF && !ferror(save) && !fclose(save));
    uint8_t seen[VISITED_BYTES];
    visual_state_reset();
    assert(save_read(sram, game, &(RunState){.seen = seen}) && z_resume().waiting);
}

static void audit_checkpoint_target(unsigned game, unsigned object, bool carried) {
    Targets nearby, bag;
    story_targets(game, &nearby, &bag);
    const Targets *targets = carried ? &bag : &nearby;
    bool visible = false;
    for (unsigned i = 0; i < targets->count; i++) visible |= targets->id[i] == object;
    assert(visible);
    unsigned room = z_global(0);
    bool *already_checked = carried ? &qa_carried_action_menu_checked[game][room][object]
                                   : &qa_action_menu_checked[game][room][object];
    *already_checked = false;
    audit_default_action_menu(room, object, carried);
}

static void profile_branch_command(const char *command) {
    response_reset();
    assert(z_submit(command) && z_run(1000000) == Z_PROMPT && !replay_response_overflow);
}

static void audit_profile_pickup(unsigned game, unsigned object, const char *command) {
    audit_checkpoint_target(game, object, false);
    profile_branch_command(command);
    audit_checkpoint_target(game, object, true);
}

void audit_damaged_equipment_profiles(unsigned game) {
    if (game == 0) {
        restore_profile_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-191-lit.sav");
        profile_branch_command("take pump");
        profile_branch_command("south");
        profile_branch_command("south");
        profile_branch_command("east");
        profile_branch_command("down");
        profile_branch_command("inflate plastic with pump");
        profile_branch_command("enter boat");
        audit_profile_pickup(0, 68, "take punctured boat");

        restore_profile_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/boat-on-land.sav");
        profile_branch_command("throw lantern at ground");
        audit_profile_pickup(0, 163, "take broken lantern");
    } else if (game == 1) {
        restore_profile_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/aquarium-intact.sav");
        profile_branch_command("throw lantern at ground");
        audit_profile_pickup(1, 167, "take broken lantern");
    } else {
        restore_profile_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/cliff-man.sav");
        profile_branch_command("tie rope to chest");
        for (unsigned i = 0; i < 3; i++) profile_branch_command("wait");
        profile_branch_command("grab rope");
        profile_branch_command("throw staff off cliff");
        profile_branch_command("down");
        audit_profile_pickup(2, 83, "take broken staff");

        restore_profile_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/lamp-carried.sav");
        profile_branch_command("throw lamp at ground");
        audit_profile_pickup(2, 145, "take broken lantern");
    }
}

void audit_zork1_profile_branches(void) {
    restore_profile_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-224-lit.sav");
    profile_branch_command("open tube");
    audit_checkpoint_target(0, 136, false); // Viscous material
    profile_branch_command("take tube");
    audit_checkpoint_target(0, 136, true);

    restore_profile_checkpoint(0, "qa/mgba-room-gallery/checkpoints/zork-1-room-141.sav");
    profile_branch_command("open egg with sword");
    audit_checkpoint_target(0, 115, true); // Broken egg
    audit_checkpoint_target(0, 149, true); // Broken canary
    profile_branch_command("drop egg");
    audit_checkpoint_target(0, 115, false);
    audit_checkpoint_target(0, 149, false);
    restore_profile_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-89-lit.sav");
    profile_branch_command("close lid");
    profile_branch_command("turn switch with screwdriver");
    profile_branch_command("open lid");
    audit_checkpoint_target(0, 142, false); // Vitreous slag
    puts("Zork I profile branches: seven target states checked.");
}

void audit_submerged_equipment_profiles(void) {
    restore_profile_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-124-lit.sav");
    profile_branch_command("north");
    profile_branch_command("enter lake");
    profile_branch_command("down");
    audit_checkpoint_target(2, 168, false); // Burned-out torch

    restore_profile_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-102-lit.sav");
    profile_branch_command("enter lake");
    profile_branch_command("down");
    audit_checkpoint_target(2, 185, false); // Waterlogged lantern
}

void audit_balloon_wreck_profile(void) {
    restore_profile_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/balloon-air.sav");
    // Keep the balloon in the lower air rooms until the fuel burns out.
    for (unsigned i = 0; i < 80 && z_global(0) != 176; i++) {
        if (z_global(0) == 113 && z_attr(126, ATTR_OPEN))
            profile_branch_command("close receptacle");
        if (z_global(0) == 34 && !z_attr(126, ATTR_OPEN))
            profile_branch_command("open receptacle");
        profile_branch_command("wait");
    }
    assert(z_global(0) == 176);
    audit_checkpoint_target(1, 60, false); // Broken balloon
}

void audit_zork3_puzzle_and_vial_profiles(void) {
    restore_profile_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/puzzle-initial.sav");
    profile_branch_command("push south wall");
    profile_branch_command("southeast");
    profile_branch_command("south");
    profile_branch_command("south");
    profile_branch_command("push east wall");
    profile_branch_command("south");
    audit_checkpoint_target(2, 149, false); // Royal Puzzle exit slot

    restore_profile_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/guardians-before-potion.sav");
    profile_branch_command("open vial");
    audit_checkpoint_target(2, 201, true); // Liquid in the vial
    profile_branch_command("drop vial");
    audit_checkpoint_target(2, 201, false);
}

// These gallery saves expose targets absent from the winning routes and the
// initial-room sweep. Re-audit every saved variation against the full filter.
void audit_gallery_action_variants(unsigned game) {
    static const struct {
        unsigned game, object;
        bool carried;
        const char *save;
    } cases[] = {
        {0, 65, false,
         "route-data/zork-i-mine-audit/window-open.sav"},
        {1, 24, true,
         "checkpoints/zork-2-room-95.sav"},
        {1, 24, true,
         "checkpoints/zork-2-room-226.sav"},
        {1, 150, false,
         "route-data/zork-ii-art/re-audit/princess-awake.sav"},
        {2, 137, false,
         "route-data/zork-iii-audit/cliff-man.sav"},
        {0, 138, true,
         "route-data/zork-i-mine-audit/bottle-carried.sav"},
        {0, 138, true,
         "route-data/zork-i-mine-audit/cyclops-food-start.sav"},
        {0, 186, true,
         "route-data/zork-i-mine-audit/bottle-carried.sav"},
        {0, 186, true,
         "route-data/zork-i-mine-audit/cyclops-food-start.sav"},
        {0, 230, false,
         "route-data/zork-i-mine-audit/mailbox-empty-open.sav"},
        {0, 230, false,
         "route-data/zork-i-mine-audit/mailbox-open-with-leaflet.sav"},
        {1, 23, true,
         "checkpoints/zork-2-room-142.sav"},
        {1, 23, true,
         "checkpoints/zork-2-room-185.sav"},
        {1, 23, true,
         "checkpoints/zork-2-room-226.sav"},
        {1, 23, true,
         "checkpoints/zork-2-room-95.sav"},
        {1, 23, true,
         "route-data/zork-ii-art/re-audit/balloon-unlit.sav"},
        {1, 23, true,
         "route-data/zork-ii-art/re-audit/bomb-ready.sav"},
        {1, 58, false,
         "route-data/zork-ii-art/re-audit/cerberus-collared.sav"},
        {1, 100, false,
         "route-data/zork-ii-art/re-audit/keyhole-knocked.sav"},
        {1, 137, false,
         "route-data/zork-ii-art/re-audit/keyhole-knocked.sav"},
        {1, 214, true,
         "checkpoints/zork-2-room-226.sav"},
        {1, 214, true,
         "checkpoints/zork-2-room-95.sav"},
        {0, 240, false,
         "route-data/zork-i-mine-audit/shortcut-from-house.sav"},
        {0, 138, false,
         "route-data/zork-i-mine-audit/cyclops-sleep.sav"},
        {1, 181, true,
         "route-data/zork-ii-finish/re-audit/route-117-lit.sav"},
        {1, 181, true,
         "checkpoints/zork-2-room-142.sav"},
        {1, 100, false,
         "route-data/zork-ii-art/re-audit/wooden-door-open.sav"},
        {1, 181, true,
         "route-data/zork-ii-finish/re-audit/route-63-lit.sav"},
        {1, 23, true,
         "route-data/zork-ii-finish/re-audit/route-63-lit.sav"},
        {1, 181, true,
         "route-data/zork-ii-finish/re-audit/quarters-5.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/route-100-lit.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/route-119-lit.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/route-134-lit.sav"},
        {2, 77, true,
         "checkpoints/zork-iii-narrow-161.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/route-162-lit.sav"},
        {2, 77, true,
         "checkpoints/zork-iii-narrow-178.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/route-186-lit.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/route-221-lit.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/route-224-lit.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/route-23-lit.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/route-44-lit.sav"},
        {2, 77, true,
         "checkpoints/zork-iii-narrow-51.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/guardians-after-potion.sav"},
        {2, 77, true,
         "checkpoints/zork-iii-narrow-58.sav"},
        {2, 77, true,
         "route-data/zork-iii-audit/route-8-lit.sav"},
        {2, 50, false,
         "route-data/zork-iii-audit/route-81-lit.sav"},
    };
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        if (cases[i].game != game) continue;
        char path[160];
        snprintf(path, sizeof(path), "qa/mgba-room-gallery/%s", cases[i].save);
        restore_profile_checkpoint(game, path);
        audit_checkpoint_target(game, cases[i].object, cases[i].carried);
    }
}

void audit_gallery_profile_gaps(unsigned game) {
    static const char *const directories[] = {
        "zork-i-mine-audit", "zork-ii-art/re-audit", "zork-iii-audit"
    };
    static const struct {
        unsigned game, object;
        bool carried;
        const char *save;
    } cases[] = {
        {0, 29, false, "grating-exposed.sav"},
        {0, 29, false, "grating-locked-below.sav"},
        {0, 29, false, "grating-open-above.sav"},
        {0, 29, false, "grating-open-below.sav"},
        {0, 29, false, "grating-return.sav"},
        {0, 76, true, "mailbox-closed.sav"},
        {0, 76, true, "mailbox-empty-open.sav"},
        {0, 76, false, "mailbox-open-with-leaflet.sav"},
        {0, 49, false, "maintenance-flooding.sav"},
        {0, 76, true, "window-jammed.sav"},
        {0, 76, true, "window-open.sav"},
        {1, 133, false, "banker-timeout.sav"},
        {1, 115, false, "banker-timeout.sav"},
        {1, 239, false, "volcano-gnome-offer.sav"},
        {2, 22, true, "guardians-after-potion.sav"},
        {2, 22, true, "guardians-before-potion.sav"},
        {2, 22, true, "route-105-lit.sav"},
        {2, 22, true, "route-119-lit.sav"},
        {2, 22, true, "route-221-lit.sav"},
        {2, 22, true, "route-224-lit.sav"},
        {2, 22, true, "route-44-lit.sav"},
        {2, 22, true, "route-54-lit.sav"},
        {2, 214, false, "sailor-visible.sav"},
    };
    unsigned checked = 0;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        if (cases[i].game != game) continue;
        char path[160];
        snprintf(path, sizeof(path), "qa/mgba-room-gallery/route-data/%s/%s",
                 directories[game], cases[i].save);
        restore_profile_checkpoint(game, path);
        audit_checkpoint_target(game, cases[i].object, cases[i].carried);
        checked++;
    }
    printf("Zork %u gallery profile gaps: %u saved target states checked.\n", game + 1, checked);
}

// Every target in every gallery save, for the states the routes pass by: a
// museum door still closed, or a room before its treasure is taken.
void audit_gallery_save_profiles(unsigned game) {
    static const struct { unsigned game; const char *saves; } folders[] = {
        {0, "route-data/zork-i-mine-audit/*.sav"}, {1, "route-data/zork-ii-art/re-audit/*.sav"},
        {1, "route-data/zork-ii-finish/re-audit/*.sav"}, {2, "route-data/zork-iii-audit/*.sav"},
    };
    unsigned checked = 0;
    for (unsigned i = 0; i < sizeof folders / sizeof *folders; i++) {
        if (folders[i].game != game) continue;
        char pattern[160];
        snprintf(pattern, sizeof pattern, "qa/mgba-room-gallery/%s", folders[i].saves);
        glob_t saves; // Sorted, so the audit's order never depends on the disk.
        assert(!glob(pattern, 0, NULL, &saves) && saves.gl_pathc);
        for (size_t save = 0; save < saves.gl_pathc; save++) {
            restore_profile_checkpoint(game, saves.gl_pathv[save]);
            Targets nearby, bag;
            story_targets(game, &nearby, &bag);
            unsigned room = z_global(0);
            for (unsigned t = 0; t < nearby.count; t++) audit_saved_action_menu(room, nearby.id[t], false);
            for (unsigned t = 0; t < bag.count; t++) audit_saved_action_menu(room, bag.id[t], true);
            checked++;
        }
        globfree(&saves);
    }
    printf("Zork %u gallery saves: every menu in %u saves checked.\n", game + 1, checked);
}
