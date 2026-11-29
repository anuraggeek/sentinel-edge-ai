/* src/drivers/ir_remote.h */
#ifndef IR_REMOTE_H
#define IR_REMOTE_H
#include <stdint.h>

typedef enum {
    IR_CMD_NONE = 0x00,
    IR_CMD_0 = 0x98,
    IR_CMD_1 = 0xA2,
    IR_CMD_2 = 0x62,
    IR_CMD_3 = 0xE2,
    IR_CMD_UP = 0x18,
    IR_CMD_DOWN = 0x4A,
    IR_CMD_LEFT = 0x10,
    IR_CMD_RIGHT = 0x5A,
    IR_CMD_OK = 0x38,
} ir_cmd_e;

void ir_remote_init(void);
ir_cmd_e ir_remote_get_cmd(void);

#endif
