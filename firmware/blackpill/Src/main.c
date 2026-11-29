/* Src/main.c - Sentinel robot base: sensors -> patrol brain -> motors, plus the hub link */
#include "drivers/mcu_init.h"
#include "drivers/io.h"
#include "drivers/uart.h"
#include "drivers/link_uart.h"
#include "drivers/ir_remote.h"
#include "drivers/vl53l0x.h"
#include "app/drive.h"
#include "app/line.h"
#include "app/patrol.h"
#include "app/hub_protocol.h"

#define TELEMETRY_PERIOD_MS (250U)

static uint16_t to_patrol_range(uint16_t mm)
{
    return (mm >= VL53L0X_OUT_OF_RANGE) ? PATROL_NO_RANGE : mm;
}

static patrol_cmd_e ir_to_cmd(ir_cmd_e ir, patrol_state_e state)
{
    switch (ir) {
    case IR_CMD_OK:
        return (state == PATROL_STATE_IDLE) ? PATROL_CMD_START : PATROL_CMD_STOP;
    case IR_CMD_UP:
        return PATROL_CMD_MANUAL_FORWARD;
    case IR_CMD_DOWN:
        return PATROL_CMD_MANUAL_REVERSE;
    case IR_CMD_LEFT:
        return PATROL_CMD_MANUAL_LEFT;
    case IR_CMD_RIGHT:
        return PATROL_CMD_MANUAL_RIGHT;
    case IR_CMD_1:
        return PATROL_CMD_INVESTIGATE; /* test the hub's "sound heard" behaviour */
    case IR_CMD_2:
        return PATROL_CMD_HOLD; /* test the hub's "person seen" behaviour */
    default:
        return PATROL_CMD_NONE;
    }
}

int main(void)
{
    mcu_init();
    uart_init();
    link_uart_init();
    drive_init();
    line_init();
    ir_remote_init();
    const bool tof_ok = vl53l0x_init();
    uart_puts(tof_ok ? "sentinel: ready\n" : "sentinel: VL53L0X init failed\n");

    struct patrol patrol;
    struct hub_parser parser;
    patrol_init(&patrol, millis());
    hub_parser_init(&parser);
    vl53l0x_ranges_t ranges = { VL53L0X_OUT_OF_RANGE, VL53L0X_OUT_OF_RANGE, VL53L0X_OUT_OF_RANGE };
    uint32_t next_telemetry = 0;

    while (1) {
        struct patrol_input in = { .now_ms = millis(), .cmd = PATROL_CMD_NONE };

        bool fresh = false;
        if (tof_ok) {
            vl53l0x_read_range_multiple(ranges, &fresh);
        }
        in.range_front_mm = to_patrol_range(ranges[VL53L0X_IDX_FRONT]);
        in.range_left_mm = to_patrol_range(ranges[VL53L0X_IDX_LEFT]);
        in.range_right_mm = to_patrol_range(ranges[VL53L0X_IDX_RIGHT]);
        in.edge = line_get();

        char c;
        while (link_uart_getc(&c)) {
            const patrol_cmd_e cmd = hub_parser_feed(&parser, c);
            if (cmd != PATROL_CMD_NONE) {
                in.cmd = cmd;
            }
        }
        const patrol_cmd_e ir = ir_to_cmd(ir_remote_get_cmd(), patrol.state);
        if (ir != PATROL_CMD_NONE) {
            in.cmd = ir; /* the remote in your hand wins */
        }

        const struct patrol_output out = patrol_step(&patrol, &in);
        if (out.stop) {
            drive_stop();
        } else {
            drive_set(out.dir, out.speed);
        }
        io_set_out(IO_TEST_LED, (patrol.state == PATROL_STATE_IDLE) ? IO_OUT_HIGH : IO_OUT_LOW);

        if ((int32_t)(in.now_ms - next_telemetry) >= 0) {
            char line[HUB_TEL_MAX];
            hub_format_telemetry(line, patrol.state, in.range_front_mm, in.range_left_mm,
                                 in.range_right_mm, in.edge);
            link_uart_puts(line);
            next_telemetry = in.now_ms + TELEMETRY_PERIOD_MS;
        }
    }
    return 0;
}
