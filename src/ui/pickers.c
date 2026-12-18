#include "pickers.h"

#include "../text.h"
#include "../zmachine.h"
#include "theme.h"
#include "widgets.h"

static const char keys[] = "abcdefghijklmnopqrstuvwxyz0123456789.,'\"-!?:";
_Static_assert(sizeof keys - 1 == KEYBOARD_SPACE, "the Space key follows the last character key");

static const char *const word_titles[] = {
    [WORDS_SAY] = "Say", [WORDS_ANSWER] = "Answer",
    [WORDS_COMMAND] = "Command words", [WORDS_GREET] = "Greet"
};

void keyboard_open(Keyboard *keyboard) {
    keyboard->text[0] = 0;
    keyboard->cursor = 0;
}

KeyboardResult keyboard_press(Keyboard *keyboard, uint16_t pressed) {
    // B goes back. Select and the Delete key both erase the last character.
    unsigned *cursor = &keyboard->cursor;
    if (pressed & KEY_B) return KEYBOARD_BACK;
    if (pressed & KEY_START) return KEYBOARD_SEND;
    if (pressed & KEY_LEFT) rotate(cursor, KEYBOARD_KEY_COUNT, false);
    else if (pressed & KEY_RIGHT) rotate(cursor, KEYBOARD_KEY_COUNT, true);
    else if (pressed & KEY_UP) {
        // A wide key goes up to its first column.
        if (*cursor == KEYBOARD_DELETE) *cursor = 38;
        else if (*cursor >= 10) *cursor -= 10;
    } else if (pressed & KEY_DOWN) {
        unsigned below = *cursor + 10;
        if (below < KEYBOARD_SPACE) *cursor = below;
        else if (*cursor < 40) *cursor = *cursor % 10 < 8 ? KEYBOARD_SPACE : KEYBOARD_DELETE;
    } else if ((pressed & KEY_SELECT) ||
               ((pressed & (KEY_A | KEY_R)) == KEY_A && *cursor == KEYBOARD_DELETE)) {
        unsigned p = 0;
        while (keyboard->text[p]) p++;
        if (p) keyboard->text[p - 1] = 0;
    } else if (pressed & (KEY_A | KEY_R)) {
        char key[2] = {(pressed & KEY_R) || *cursor == KEYBOARD_SPACE ? ' ' : keys[*cursor], 0};
        unsigned capacity = z_input_limit() + 1;
        if (capacity > sizeof(keyboard->text)) capacity = sizeof(keyboard->text);
        append_text(keyboard->text, capacity, key);
    }
    return KEYBOARD_STAY;
}

void keyboard_draw(const Keyboard *keyboard) {
    const char *command = keyboard->text;
    header("Enter command", NULL);
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    box(5, 22, 230, 32, UI_INK, UI_LINE);
    paragraph(10, 27, 218, 2, *command ? command : "Choose letters. Press Start to send.", *command ? UI_PAPER : UI_DIM);
    for (unsigned i = 0; i < KEYBOARD_KEY_COUNT; i++) {
        unsigned column = i == KEYBOARD_DELETE ? 8 : i % 10;
        int x = 7 + (int)column * 23, y = 60 + (int)(i / 10) * 16;
        bool active = i == keyboard->cursor;
        bool erase = i == KEYBOARD_DELETE, space = i == KEYBOARD_SPACE;
        int width = erase ? 41 : space ? 87 : 18;
        box(x, y, width, 13, active ? UI_CURSOR_FILL : UI_INK, active ? UI_GOLD : UI_LINE);
        char key[2] = {i < KEYBOARD_SPACE ? keys[i] : 0, 0};
        const char *caption = erase ? "Delete" : space ? "Space" : key;
        label(x + (width - label_width(caption)) / 2, y + 3, caption,
              erase && !*command ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
    }
    FOOTER({KEY_R, "Space", 0}, {KEY_SELECT, "Delete", DIM_IF(!*command, KEY_SELECT)},
           {KEY_START, "Send", DIM_IF(!*command, KEY_START)}, {KEY_B, "Back", 0});
}

void speech_open(SpeechPicker *speech, WordMode mode) {
    speech->mode = mode;
    speech->letter = speech->spoken_count = 0;
    speech->delete_focused = false;
}

static unsigned speech_word_limit(const SpeechPicker *speech) {
    return speech->mode == WORDS_COMMAND ? WORDS_PER_COMMAND : WORDS_PER_PHRASE;
}

void speech_phrase(const SpeechPicker *speech, char phrase[WORDS_PER_COMMAND * Z_WORD_MAX]) {
    phrase[0] = 0;
    for (unsigned i = 0; i < speech->spoken_count; i++) {
        char word[Z_WORD_MAX];
        speech_word(speech->spoken[i], word);
        if (i) append_text(phrase, WORDS_PER_COMMAND * Z_WORD_MAX, " ");
        append_text(phrase, WORDS_PER_COMMAND * Z_WORD_MAX, word);
    }
}

static void collect_words(SpeechPicker *speech, bool (*word_allowed)(const char *word)) {
    speech->word = speech->word_count = 0;
    unsigned size = z_dictionary_size();
    for (unsigned i = 0; i < size && speech->word_count < SPEECH_WORDS_MAX; i++) {
        char word[Z_WORD_MAX];
        speech_word(i, word);
        if (word[0] != 'a' + (int)speech->letter) continue;
        if (word_allowed && !word_allowed(word)) continue;
        speech->words[speech->word_count++] = i;
    }
}

SpeechResult speech_press(SpeechPicker *speech, uint16_t pressed, bool showing_words,
                          bool (*word_allowed)(const char *word)) {
    unsigned *letter = &speech->letter, *word = &speech->word;
    if (pressed & KEY_START) return SPEECH_SEND;
    if (pressed & KEY_B) {
        speech->delete_focused = false;
        return showing_words ? SPEECH_SHOW_LETTERS : SPEECH_BACK;
    }
    if (pressed & KEY_SELECT) {
        if (speech->spoken_count) speech->spoken_count--;
    } else if (speech->delete_focused) {
        if (pressed & (KEY_DOWN | KEY_LEFT)) speech->delete_focused = false;
        else if ((pressed & KEY_A) && speech->spoken_count) speech->spoken_count--;
    } else if (!showing_words) {
        if (pressed & KEY_LEFT) rotate(letter, 26, false);
        else if (pressed & KEY_RIGHT) rotate(letter, 26, true);
        else if (pressed & KEY_UP) {
            if (*letter >= LETTER_COLUMNS) *letter -= LETTER_COLUMNS;
            else speech->delete_focused = true;
        } else if ((pressed & KEY_DOWN) && *letter + LETTER_COLUMNS < 26) *letter += LETTER_COLUMNS;
        else if ((pressed & KEY_A) && speech->spoken_count < speech_word_limit(speech)) {
            collect_words(speech, word_allowed);
            return SPEECH_SHOW_WORDS;
        }
    } else if (speech->word_count) {
        unsigned count = speech->word_count;
        if (pressed & KEY_UP) rotate(word, count, false);
        else if (pressed & KEY_DOWN) rotate(word, count, true);
        else if ((pressed & KEY_LEFT) && *word >= WORD_ROWS) *word -= WORD_ROWS;
        else if (pressed & KEY_RIGHT) {
            if (*word + WORD_ROWS < count && (*word / WORD_ROWS & 1u) == 0) *word += WORD_ROWS;
            else speech->delete_focused = true;
        } else if (pressed & (KEY_L | KEY_R)) {
            unsigned pages = (count + WORD_PAGE - 1) / WORD_PAGE;
            unsigned current = *word / WORD_PAGE;
            rotate(&current, pages, pressed & KEY_R);
            *word = current * WORD_PAGE;
        } else if (pressed & KEY_A) {
            speech->spoken[speech->spoken_count++] = speech->words[*word];
            return SPEECH_SHOW_LETTERS;
        }
    } else if (pressed & KEY_RIGHT) speech->delete_focused = true;
    return SPEECH_STAY;
}

void speech_draw(const SpeechPicker *speech, bool showing_words) {
    char phrase[WORDS_PER_COMMAND * Z_WORD_MAX];
    unsigned spoken_count = speech->spoken_count, word_count = speech->word_count;
    bool delete_focused = speech->delete_focused;
    speech_phrase(speech, phrase);
    header(word_titles[speech->mode], NULL);
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    box(6, 22, 228, 23, UI_INK, UI_LINE);
    paragraph(12, 26, 216, 2, *phrase ? phrase : "Choose words, then press Start.", *phrase ? UI_PAPER : UI_DIM);
    box(181, 47, 47, 13, delete_focused ? UI_CURSOR_FILL : UI_INK, delete_focused ? UI_GOLD : UI_LINE);
    label(181 + (47 - label_width("Delete")) / 2, 50, "Delete",
          !spoken_count ? UI_DIM : delete_focused ? UI_FOCUS_TEXT : UI_PAPER);
    if (!showing_words) {
        label(8, 54, spoken_count == speech_word_limit(speech) ? "Phrase full. Send or erase a word." : "First letter",
              UI_DIM);
        for (unsigned i = 0; i < 26; i++) {
            int x = 8 + (i % LETTER_COLUMNS) * 25, y = 68 + (i / LETTER_COLUMNS) * 23;
            bool active = !delete_focused && speech->letter == i;
            box(x, y, 20, 17, active ? UI_CURSOR_FILL : UI_INK, active ? UI_GOLD : UI_LINE);
            char letter[] = {(char)('A' + i), 0};
            label(x + 8, y + 5, letter, active ? UI_FOCUS_TEXT : UI_PAPER);
        }
    } else {
        unsigned first = speech->word - speech->word % WORD_PAGE;
        char letter[] = {(char)('A' + speech->letter), 0};
        label(8, 50, letter, UI_GOLD);
        for (unsigned i = first; i < word_count && i < first + WORD_PAGE; i++) {
            int x = 8 + ((i - first) / WORD_ROWS) * 113, y = 62 + ((i - first) % WORD_ROWS) * 13;
            char word[Z_WORD_MAX];
            speech_word(speech->words[i], word);
            bool active = !delete_focused && i == speech->word;
            if (active) draw_selected_row(x, y, 107, 12);
            label(x + 5, y + 2, word, active ? UI_FOCUS_TEXT : UI_PAPER);
        }
        if (!word_count) label(8, 70, "No words under this letter.", UI_DIM);
    }
    bool full = spoken_count >= speech_word_limit(speech);
    FootHint hints[5] = {
        {KEY_A, delete_focused ? "Delete" : !showing_words ? "Choose" : "Add",
         DIM_IF(delete_focused ? !spoken_count : full || (showing_words && !word_count), KEY_A)},
        {KEY_SELECT, "Delete", DIM_IF(!spoken_count, KEY_SELECT)},
        {KEY_START, "Send", DIM_IF(!spoken_count, KEY_START)},
        {KEY_B, "Back", 0},
        {KEY_L | KEY_R, "Page", 0},
    };
    footer_hints(hints, showing_words && word_count > WORD_PAGE ? 5 : 4);
}

void dial_open(Dial *dial, bool year) {
    dial->count = year ? sizeof(dial->digits) : 1;
    for (unsigned i = 0; i < sizeof(dial->digits); i++) dial->digits[i] = 0;
    dial->digits[0] = dial->count == 1 ? 1 : 0;
    dial->cursor = 0;
}

DialResult dial_press(Dial *dial, uint16_t pressed) {
    bool year = dial->count > 1;
    if (pressed & KEY_B) return DIAL_BACK;
    if (pressed & KEY_LEFT) rotate(&dial->cursor, dial->count, false);
    else if (pressed & KEY_RIGHT) rotate(&dial->cursor, dial->count, true);
    else if (pressed & (KEY_UP | KEY_DOWN)) {
        unsigned minimum = year ? 0 : 1, count = year ? 10 : 8;
        unsigned value = dial->digits[dial->cursor] - minimum;
        rotate(&value, count, pressed & KEY_UP);
        dial->digits[dial->cursor] = value + minimum;
    } else if (pressed & KEY_A) return DIAL_CONFIRM;
    return DIAL_STAY;
}

unsigned dial_value(const Dial *dial) {
    unsigned value = 0;
    for (unsigned i = 0; i < dial->count; i++) value = value * 10 + dial->digits[i];
    return value;
}

void dial_draw(const Dial *dial, const char *name) {
    header(name, NULL);
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    bool year = dial->count > 1;
    label(12, 33, year ? "Choose a year" : "Choose a dial position", UI_PAPER);
    label(12, 119, year ? "Up/down changes a digit. Left/right moves." : "Up/down changes the position.", UI_DIM);
    for (unsigned i = 0; i < dial->count; i++) {
        bool active = i == dial->cursor;
        int x = 106 - (year ? 36 : 0) + i * 36;
        box(x, 62, 28, 40, active ? UI_CURSOR_FILL : UI_INK, active ? UI_GOLD : UI_LINE);
        char digit[] = {(char)('0' + dial->digits[i]), 0};
        title(x + 10, 75, digit, active ? UI_FOCUS_TEXT : UI_PAPER, 2);
    }
    FOOTER({year ? DPAD_KEYS : KEY_UP | KEY_DOWN, "Adjust", 0}, {KEY_A, "Confirm", 0},
           {KEY_B, "Back", 0});
}
