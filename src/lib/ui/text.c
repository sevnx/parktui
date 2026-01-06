#include "text.h"
#include "lib/alloc/arena.h"
#include "lib/error/exit.h"
#include "lib/error/unwrap.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

void text_draw(
  Arena* arena, const ParkTuiWindow* window, TextConfig* config, const wchar_t* text, ...) {
    assert(arena != NULL);
    assert(window != NULL);
    assert(text != NULL);
    assert(config != NULL);

    va_list args;
    va_start(args, text);

    va_list args_copy;
    va_copy(args_copy, args);

    FILE* file = fopen("/dev/null", "w");
    if (!file) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }

    int formatted_length = vfwprintf(file, text, args_copy);

    fclose(file);

    if (formatted_length < 0) {
        fprintf(stderr, "Failed to format text: %ls\n", text);
        exit(EXIT_FAILURE);
    }
    va_end(args_copy);

    wchar_t* formatted_text = arena_alloc(arena, sizeof(wchar_t) * (size_t)(formatted_length + 1));
    if (formatted_text == NULL) {
        fprintf(stderr, "Failed to allocate formatted text\n");
        exit(EXIT_FAILURE);
    }
    vswprintf(formatted_text, (size_t)(formatted_length + 1), text, args);
    va_end(args);

    if (config->wrap) {
        if (config->horizontal_alignment != TEXT_HORIZONTAL_ABSOLUTE) {
            EXIT_WITH_MESSAGE("Wrap is only supported with absolute horizontal alignment");
        }
        if (config->vertical_alignment != TEXT_VERTICAL_ABSOLUTE) {
            EXIT_WITH_MESSAGE("Wrap is only supported with absolute vertical alignment");
        }

        int start_y = config->absolute.y;
        int start_x = config->absolute.x;

        int max_width = window->content_win.size.width - start_x;
        int current_x = start_x;
        int current_y = start_y;

        wchar_t* text_ptr = formatted_text;
        wchar_t* word_start = text_ptr;

        size_t word_size = 1;
        wchar_t* word = arena_alloc(arena, sizeof(wchar_t) * word_size);
        while (*text_ptr != L'\0') {
            if (*text_ptr == L' ' || *(text_ptr + 1) == L'\0') {
                size_t word_len;
                if (*text_ptr == L' ') {
                    word_len = (size_t)(text_ptr - word_start);
                } else {
                    word_len = (size_t)(text_ptr - word_start + 1);
                }

                if (word_len == 0) {
                    word_start = text_ptr + 1;
                    text_ptr++;
                    continue;
                }

                if (word_len + 1 > word_size) {
                    // Realloc allows to resize in place, avoiding copying the whole word
                    word = arena_realloc(
                      arena, word, sizeof(wchar_t) * word_size, sizeof(wchar_t) * (word_len + 1));
                    word_size = word_len + 1;
                    if (word == NULL) {
                        fprintf(stderr, "Failed to allocate word\n");
                        exit(EXIT_FAILURE);
                    }
                }
                wcsncpy(word, word_start, word_len);
                word[word_len] = L'\0';

                int word_width = wcswidth(word, word_len);

                if (current_x != start_x && current_x + word_width > start_x + max_width) {
                    current_y++;
                    current_x = start_x;

                    if (current_y >= window->content_win.size.height) {
                        break;
                    }
                }

                if (current_y < window->content_win.size.height) {
                    UNWRAP_RESULT(mvwaddwstr(window->content_win.win, current_y, current_x, word));
                    current_x += word_width;

                    if (*text_ptr == L' ' && current_x < start_x + max_width) {
                        current_x++;
                    }
                }

                word_start = text_ptr + 1;
            }
            text_ptr++;
        }

        UNWRAP_RESULT(wnoutrefresh(window->content_win.win));
    } else {
        int x = 0;
        int y = 0;

        switch (config->vertical_alignment) {
            case TEXT_VERTICAL_ABSOLUTE:
                y = config->absolute.y;
                break;
            case TEXT_VERTICAL_TOP:
                y = 0;
                break;
            case TEXT_VERTICAL_CENTER:
                y = window->content_win.size.height / 2;
                break;
            case TEXT_VERTICAL_BOTTOM:
                y = window->content_win.size.height - 1;
                break;
        }

        switch (config->horizontal_alignment) {
            case TEXT_HORIZONTAL_CENTER:
                x = (window->content_win.size.width) / 2 -
                    wcswidth(formatted_text, wcslen(formatted_text)) / 2;
                break;
            case TEXT_HORIZONTAL_LEFT:
                x = 0;
                break;
            case TEXT_HORIZONTAL_RIGHT:
                x =
                  window->content_win.size.width - wcswidth(formatted_text, wcslen(formatted_text));
                break;
            case TEXT_HORIZONTAL_ABSOLUTE:
                x = config->absolute.x;
                break;
        }

        if (x < 0) {
            x = 0;
        }
        if (y < 0) {
            y = 0;
        }

        if (x >= window->content_win.size.width) {
            x = window->content_win.size.width - 1;
        }
        if (y >= window->content_win.size.height) {
            y = window->content_win.size.height - 1;
        }

        if (wcswidth(formatted_text, wcslen(formatted_text)) == window->content_win.size.width) {
            mvwaddwstr(window->content_win.win, y, x, formatted_text);
        } else {
            UNWRAP_RESULT(mvwaddwstr(window->content_win.win, y, x, formatted_text));
        }
        UNWRAP_RESULT(wnoutrefresh(window->content_win.win));
    }
}
