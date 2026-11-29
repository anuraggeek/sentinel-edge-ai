/* Src/app/hub_protocol.c - see hub_protocol.h */
#include "app/hub_protocol.h"
#include <string.h>

void hub_parser_init(struct hub_parser *hp)
{
    hp->len = 0;
    hp->overflow = 0;
}

static patrol_cmd_e parse_line(const char *s)
{
    static const struct
    {
        const char *text;
        patrol_cmd_e cmd;
    } table[] = {
        { "START", PATROL_CMD_START },
        { "STOP", PATROL_CMD_STOP },
        { "HOLD", PATROL_CMD_HOLD },
        { "INVESTIGATE", PATROL_CMD_INVESTIGATE },
        { "MAN F", PATROL_CMD_MANUAL_FORWARD },
        { "MAN B", PATROL_CMD_MANUAL_REVERSE },
        { "MAN L", PATROL_CMD_MANUAL_LEFT },
        { "MAN R", PATROL_CMD_MANUAL_RIGHT },
    };
    for (unsigned i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
        if (strcmp(s, table[i].text) == 0) {
            return table[i].cmd;
        }
    }
    return PATROL_CMD_NONE;
}

patrol_cmd_e hub_parser_feed(struct hub_parser *hp, char c)
{
    if (c == '\r') {
        return PATROL_CMD_NONE;
    }
    if (c == '\n') {
        patrol_cmd_e cmd = PATROL_CMD_NONE;
        if (!hp->overflow) {
            hp->line[hp->len] = '\0';
            cmd = parse_line(hp->line);
        }
        hub_parser_init(hp);
        return cmd;
    }
    if (hp->len < HUB_LINE_MAX - 1U) {
        hp->line[hp->len++] = c;
    } else {
        hp->overflow = 1; /* drop the whole line */
    }
    return PATROL_CMD_NONE;
}

static char *put_str(char *p, const char *s)
{
    while (*s) {
        *p++ = *s++;
    }
    return p;
}

static char *put_uint(char *p, uint32_t v)
{
    char buf[10];
    int n = 0;
    do {
        buf[n++] = (char)('0' + (v % 10U));
        v /= 10U;
    } while (v > 0U);
    while (n > 0) {
        *p++ = buf[--n];
    }
    return p;
}

void hub_format_telemetry(char *out, patrol_state_e state, uint16_t front, uint16_t left,
                          uint16_t right, line_e edge)
{
    char *p = put_str(out, "TEL ");
    p = put_str(p, patrol_state_name(state));
    *p++ = ' ';
    p = put_uint(p, front);
    *p++ = ' ';
    p = put_uint(p, left);
    *p++ = ' ';
    p = put_uint(p, right);
    *p++ = ' ';
    p = put_uint(p, (uint32_t)edge);
    *p++ = '\n';
    *p = '\0';
}
