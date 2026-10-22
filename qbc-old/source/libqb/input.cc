/**
 * input.cc - INPUT statement functions
 */

#include "libqb.h"
#include <cstdlib>

/* External helper function */
extern void write_char_to_buffer(char ch, qb_byte attr);

/* INPUT statement - input string (raylib-based with real-time echo) */
int QB_InputString(const char *prompt, std::string &value) {
    /* Display prompt */
    if (prompt) {
        QB_Print(prompt);
    }

    /* Save current cursor position for input editing */
    int input_start_x = g_rt.cursor_x;
    std::string input_buffer;

    qb_byte attr = (g_rt.text_background << 4) | (g_rt.text_foreground & 0x0F);

    /* Input loop - read characters until Enter is pressed */
    while (!WindowShouldClose()) {
        /* Process events */
        QB_ProcessEvents();

        /* Check for key press */
        int key = GetKeyPressed();
        if (key != 0) {
            if (key == KEY_ENTER) {
                /* Enter pressed - finish input */
                break;
            } else if (key == KEY_BACKSPACE || key == KEY_DELETE) {
                /* Backspace - delete last character */
                if (!input_buffer.empty()) {
                    input_buffer.pop_back();

                    /* Move cursor back and clear character */
                    if (g_rt.cursor_x > input_start_x) {
                        g_rt.cursor_x--;
                        g_rt.text_buffer_pages[g_rt.active_text_page][g_rt.cursor_y][g_rt.cursor_x] = ' ';
                        g_rt.text_attr_pages[g_rt.active_text_page][g_rt.cursor_y][g_rt.cursor_x] = attr;
                    }
                }
            } else if (key >= 32 && key <= 126) {
                /* Printable character - add to buffer */
                input_buffer += (char)key;

                /* Echo character to display */
                write_char_to_buffer((char)key, attr);
            }

            /* Update display after each keystroke */
            QB_TextUpdate();
        }

        /* Small delay to prevent CPU spinning */
        WaitTime(0.01);
    }

    value = input_buffer;

    /* Print newline after input */
    QB_PrintNewline();

    return QB_OK;
}

/* INPUT statement - input integer */
int QB_InputInt(const char *prompt, qb_int64 *value) {
    std::string buffer;
    int result = QB_InputString(prompt, buffer);
    if (result != QB_OK) {
        return result;
    }

    char *endptr;
    *value = strtoll(buffer.c_str(), &endptr, 10);
    if (endptr == buffer.c_str()) {
        /* Invalid input - redisplay prompt and try again */
        QB_Print("?Redo from start");
        QB_PrintNewline();
        return QB_InputInt(prompt, value);
    }

    return QB_OK;
}

/* INPUT statement - input double */
int QB_InputDouble(const char *prompt, qb_double *value) {
    std::string buffer;
    int result = QB_InputString(prompt, buffer);
    if (result != QB_OK) {
        return result;
    }

    char *endptr;
    *value = strtod(buffer.c_str(), &endptr);
    if (endptr == buffer.c_str()) {
        /* Invalid input - redisplay prompt and try again */
        QB_Print("?Redo from start");
        QB_PrintNewline();
        return QB_InputDouble(prompt, value);
    }

    return QB_OK;
}

/* LINE INPUT statement - input entire line including commas */
int QB_LineInput(const char *prompt, std::string &value) {
    /* LINE INPUT is similar to INPUTString but doesn't parse delimiters */
    return QB_InputString(prompt, value);
}

/* INPUT$ function - read single character from keyboard (no echo, no Enter
 * required) */
int QB_InputChar(char *ch) {
    if (!ch) {
        return QB_ERR_ILLEGAL_FC;
    }

    /* Wait for a key press */
    while (!WindowShouldClose()) {
        /* Process events */
        QB_ProcessEvents();

        /* Check for key press */
        int key = GetKeyPressed();
        if (key != 0) {
            if (key >= 32 && key <= 126) {
                /* Printable character */
                *ch = (char)key;
                return QB_OK;
            }
            /* Ignore non-printable keys (Enter, Backspace, etc.) */
        }

        /* Small delay to prevent CPU spinning */
        WaitTime(0.01);
    }

    return QB_ERR_DEVICE_IO; /* Window closed */
}

/* INPUT$ function - read N characters from keyboard (no echo, no Enter
 * required) */
std::string QB_INPUT(qb_int64 count) {
    std::string result;
    if (count <= 0) {
        return result;
    }

    for (qb_int64 i = 0; i < count; i++) {
        char ch = 0;
        int ret = QB_InputChar(&ch);
        if (ret != QB_OK) {
            break;
        }
        result += ch;
    }

    return result;
}
