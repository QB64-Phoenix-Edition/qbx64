/**
 * print.cc - PRINT statement functions
 */

#include "libqb.h"
#include <cstdio>

/* External helper function */
extern void write_char_to_buffer(char ch, qb_byte attr);

/* PRINT statement - print text string */
void QB_Print(const char *text) {
    if (!text) {
        return;
    }

    qb_byte attr = (g_rt.text_background << 4) | (g_rt.text_foreground & 0x0F);

    for (size_t i = 0; text[i] != '\0'; i++) {
        write_char_to_buffer(text[i], attr);
    }

    /* Update the graphics display to show the text */
    QB_TextUpdate();
}

/* PRINT statement - print integer */
void QB_PrintInt(qb_int64 value) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%lld", (long long)value);
    QB_Print(buffer);
}

/* PRINT statement - print double */
void QB_PrintDouble(qb_double value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.15g", value);
    QB_Print(buffer);
}

/* PRINT statement - print string (alias for QB_Print) */
void QB_PrintString(const char *str) {
    QB_Print(str);
}

/* PRINT statement - print newline */
void QB_PrintNewline(void) {
    write_char_to_buffer('\n', 0);
    QB_TextUpdate();
}

/* PRINT statement - TAB - move to specified column */
void QB_PrintTab(int columns) {
    if (columns < 1) {
        columns = 1;
    }

    /* Calculate target column (1-based) */
    int target = ((g_rt.cursor_x + columns - 1) / columns) * columns;

    while (g_rt.cursor_x < target && g_rt.cursor_x < g_rt.text_width) {
        write_char_to_buffer(' ', (g_rt.text_background << 4) | (g_rt.text_foreground & 0x0F));
    }

    QB_TextUpdate();
}

/* PRINT statement - SPC - print spaces */
void QB_PrintSpace(int spaces) {
    if (spaces < 0) {
        spaces = 0;
    }

    qb_byte attr = (g_rt.text_background << 4) | (g_rt.text_foreground & 0x0F);
    for (int i = 0; i < spaces; i++) {
        write_char_to_buffer(' ', attr);
    }

    QB_TextUpdate();
}
