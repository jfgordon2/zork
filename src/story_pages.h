#ifndef ZORK_STORY_PAGES_H
#define ZORK_STORY_PAGES_H

#include <stdbool.h>
#include <stddef.h>

#include "interaction.h"
#include <stdint.h>

// The story's reply to the current turn, split into pages of STORY_LINES
// wrapped lines that the room screen shows one at a time.

enum { STORY_LINES = 4, RESPONSE_CAPACITY = 7168, STORY_PAGES_MAX = 256 };

extern char response[RESPONSE_CAPACITY];
extern unsigned response_size;
// Where each page starts in response[], and which page is showing.
extern uint16_t page_offsets[STORY_PAGES_MAX];
extern unsigned page_count, page;
// Set when the reply answers a command that reads something, so its lines can
// be set out like verse (see story_wrap_line).
extern bool response_is_reading;

// The command the reply answers, or empty for the opening and app messages.
extern char reply_command[COMMAND_SIZE];

void story_pages_clear(void);
// Adds story output, folding control characters and runs of blank lines.
void story_pages_append(const char *s, size_t size);
// Removes the story's opening credits, from its title line through its
// release and serial number, which How to play shows instead.
void story_pages_drop_banner(void);
// The start of the page after the one that begins at line.
const char *next_story_page(const char *base, const char *line, bool verse);
// Trims the reply and works out its pages, starting again at page 0.
void text_pages(void);

#endif
