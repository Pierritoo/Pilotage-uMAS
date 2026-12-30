#include "cli.h"

#define ASCII_CTRL_C 0x03
#define ASCII_BACKSPACE 0x08
#define ASCII_ESC 0x1B
#define ASCII_DEL 0x7F

cli_feed_t cli_line_feed(cli_line_t *line, char c)
{
    if (c == ASCII_CTRL_C || c == ASCII_ESC) {
        line->len = 0;
        line->overflow = 0;
        return CLI_FEED_STOP;
    }
    if (c == '\r' || c == '\n') {
        const int overflow = line->overflow;
        line->buf[line->len] = '\0';
        line->len = 0;
        line->overflow = 0;
        return overflow ? CLI_FEED_TOO_LONG : CLI_FEED_LINE;
    }
    if (c == ASCII_BACKSPACE || c == ASCII_DEL) {
        if (line->len > 0) {
            line->len--;
        }
    } else if (line->len < CLI_LINE_MAX - 1) {
        line->buf[line->len++] = c;
    } else {
        line->overflow = 1;
    }
    return CLI_FEED_NONE;
}
