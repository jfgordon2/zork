#include "route_text.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "zmachine.h"

const char *const route_kinds[ROUTE_KINDS] = {"winning", "button", "alternate-button", "menu"};

static void (*on_text)(unsigned room, const char *s, size_t size);
static unsigned seed;

static void story_text(const char *s, size_t size) { on_text(z_global(0), s, size); }
static void fatal(const char *reason, unsigned pc, unsigned opcode) {
    fprintf(stderr, "%s (PC %x, opcode %x)\n", reason, pc, opcode);
    abort();
}
static uint32_t entropy(void) { return seed; }

void route_text_play(unsigned chapter, const char *kind,
                     void (*text)(unsigned room, const char *s, size_t size), void (*turn)(const char *command)) {
    static const unsigned seeds[] = {7, 4372, 15};
    static const unsigned final_room[] = {244, 230, 46}, final_score[] = {350, 400, 7};
    static const ZPlatform platform = {.text = story_text, .fatal = fatal, .entropy = entropy};
    static uint8_t story[128 * 1024];
    char path[96], row[1024];
    snprintf(path, sizeof(path), "stories/zork%u.z3", chapter + 1);
    FILE *file = fopen(path, "rb");
    assert(file);
    size_t size = fread(story, 1, sizeof(story), file);
    assert(!ferror(file) && !fclose(file));

    on_text = text;
    seed = seeds[chapter];
    z_start(story, size, &platform);
    assert(z_run(2000000) == Z_PROMPT);
    if (turn) turn("");
    snprintf(path, sizeof(path), "tests/fixtures/zork%u-%s-route.tsv", chapter + 1, kind);
    file = fopen(path, "r");
    assert(file);
    while (fgets(row, sizeof(row), file)) {
        if (row[0] == '#' || row[0] == '\n' || row[0] == '\r') continue;
        row[strcspn(row, "\r\n")] = 0;
        // Every kind of route ends its rows with the command.
        const char *command = strrchr(row, '\t');
        assert(command && z_submit(command + 1));
        ZResult result = z_run(2000000);
        assert(result == Z_PROMPT || result == Z_ENDED);
        if (turn) turn(command + 1);
    }
    assert(!ferror(file) && !fclose(file));
    assert(z_global(0) == final_room[chapter] && z_global(1) == final_score[chapter]);
}
