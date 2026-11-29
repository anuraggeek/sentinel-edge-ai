/* src/app/line.c */
#include "app/line.h"
#include "drivers/adc.h"
#include <stdbool.h>

/* 12-bit STM32 ADC (0..4095): White border reflects IR -> low voltage (< 1200) */
#define LINE_WHITE_THRESHOLD (1200U)

/* Default: white tape on a darker floor marks a no-go zone (reading below threshold).
 * Build with `make EDGE=cliff` to detect drop-offs instead: over a table edge or stairs nothing
 * reflects back, so the reading goes high. */
#ifdef LINE_DETECT_CLIFF
#define LINE_SEEN(v) ((v) >= LINE_WHITE_THRESHOLD)
#else
#define LINE_SEEN(v) ((v) < LINE_WHITE_THRESHOLD)
#endif

void line_init(void)
{
    adc_init();
}

line_e line_get(void)
{
    adc_channel_values_t v;
    adc_get_channel_values(v);
    bool fl = LINE_SEEN(v[0]);
    bool fr = LINE_SEEN(v[1]);
    bool bl = LINE_SEEN(v[2]);
    bool br = LINE_SEEN(v[3]);

    if (fl && fr) {
        return LINE_FRONT;
    }
    if (bl && br) {
        return LINE_BACK;
    }
    if (fl && bl) {
        return LINE_LEFT;
    }
    if (fr && br) {
        return LINE_RIGHT;
    }
    if (fl) {
        return LINE_FRONT_LEFT;
    }
    if (fr) {
        return LINE_FRONT_RIGHT;
    }
    if (bl) {
        return LINE_BACK_LEFT;
    }
    if (br) {
        return LINE_BACK_RIGHT;
    }
    return LINE_NONE;
}
