/* Src/app/hub_protocol.h
 *
 * Text protocol on the UART link between the Black Pill and the ESP32 hub (115200 8N1).
 * One command per line, '\n' terminated:
 *
 *   hub -> robot   START | STOP | HOLD | INVESTIGATE | MAN F | MAN B | MAN L | MAN R
 *   robot -> hub   TEL <state> <front_mm> <left_mm> <right_mm> <edge>     (every 250 ms)
 *
 * Unknown lines are ignored, so either side can be upgraded independently.
 */
#ifndef HUB_PROTOCOL_H
#define HUB_PROTOCOL_H

#include <stdint.h>
#include "app/patrol.h"

#define HUB_LINE_MAX (24U)
#define HUB_TEL_MAX (64U)

struct hub_parser
{
    char line[HUB_LINE_MAX];
    uint8_t len;
    uint8_t overflow;
};

void hub_parser_init(struct hub_parser *hp);
/* Feed one received byte. Returns a command when a full, valid line has arrived. */
patrol_cmd_e hub_parser_feed(struct hub_parser *hp, char c);
/* Formats a telemetry line into out (at least HUB_TEL_MAX bytes). */
void hub_format_telemetry(char *out, patrol_state_e state, uint16_t front, uint16_t left,
                          uint16_t right, line_e edge);

#endif
