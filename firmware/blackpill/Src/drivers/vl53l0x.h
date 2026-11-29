/* src/drivers/vl53l0x.h */
#ifndef VL53L0X_H
#define VL53L0X_H
#include <stdbool.h>
#include <stdint.h>

#define VL53L0X_OUT_OF_RANGE (8190U)

typedef enum {
    VL53L0X_IDX_FRONT,
    VL53L0X_IDX_LEFT,
    VL53L0X_IDX_RIGHT,
    VL53L0X_COUNT
} vl53l0x_idx_e;

typedef uint16_t vl53l0x_ranges_t[VL53L0X_COUNT];

bool vl53l0x_init(void);
bool vl53l0x_read_range_single(vl53l0x_idx_e idx, uint16_t *range_mm);
bool vl53l0x_read_range_multiple(vl53l0x_ranges_t ranges, bool *fresh_values);

#endif
