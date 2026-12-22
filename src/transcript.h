#ifndef ZORK_TRANSCRIPT_H
#define ZORK_TRANSCRIPT_H

#include <stdbool.h>
#include <stdint.h>

// The story log: every turn's command and reply, compressed with
// transcript_codec and kept in one buffer that is saved with the game. The
// oldest entries are dropped when it fills, except the pinned room description.

enum {
    TRANSCRIPT_CAPACITY = 24576, TRANSCRIPT_ENTRY_CAPACITY = 8192, TRANSCRIPT_ENTRIES = 1024,
    LOG_SCREEN_LINES = 11
};

extern char transcript[TRANSCRIPT_CAPACITY];
// Scratch space one entry is expanded into before it is drawn or read.
extern char transcript_expanded[TRANSCRIPT_ENTRY_CAPACITY];
extern uint16_t transcript_start[TRANSCRIPT_ENTRIES], transcript_length[TRANSCRIPT_ENTRIES];
// Cache short entries; zero also lets long entries be counted on demand.
extern unsigned transcript_used, transcript_count, transcript_page;
extern bool transcript_trimmed;
// One-based index of the pinned room description, or zero if absent.
extern unsigned room_entry;

void transcript_log_clear(void);
// Rebuilds the index after a save's transcript was read into transcript[].
void transcript_log_load(unsigned size, bool trimmed);
void transcript_discard_oldest(void);
// Adds one turn. room_marker is zero or a TRANSCRIPT_ROOM_* value that pins the entry.
void transcript_log_record(const char *command, const char *response, uint8_t room_marker);
bool transcript_expand_entry(unsigned entry);
unsigned transcript_entry_rows(unsigned entry);
unsigned transcript_page_count(void);
// Where a room's own description starts in a reply: its name heading, or the
// darkness line for TRANSCRIPT_ROOM_DARKNESS. NULL if the reply has none.
const char *transcript_room_heading(const char *line, uint8_t marker, const char *room_name);
// Latest reply without the command line, or an empty string if unavailable.
const char *transcript_last_reply(void);
// Copies the latest entry's command into out, or an empty string if it has none.
void transcript_last_command(char *out, unsigned capacity);
// The pinned room description, starting at the room's heading when it can be found.
const char *transcript_room_text(const char *room_name);

// The "Story so far" screen, newest entry first, at transcript_page.
void story_log_draw(void);

#endif
