/* Host unit tests for the patrol brain and the hub protocol: make host-tests */
#include <stdio.h>
#include <string.h>
#include "app/patrol.h"
#include "app/hub_protocol.h"

static int failures;
#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                               \
            failures++;                                                                            \
        }                                                                                          \
    } while (0)

static struct patrol_input open_room(uint32_t now)
{
    struct patrol_input in = { .now_ms = now,
                               .range_front_mm = PATROL_NO_RANGE,
                               .range_left_mm = PATROL_NO_RANGE,
                               .range_right_mm = PATROL_WALL_TARGET_MM,
                               .edge = LINE_NONE,
                               .cmd = PATROL_CMD_NONE };
    return in;
}

static void test_idle_until_start(void)
{
    struct patrol p;
    patrol_init(&p, 0);
    struct patrol_input in = open_room(10);
    CHECK(patrol_step(&p, &in).stop);
    CHECK(p.state == PATROL_STATE_IDLE);
    in.cmd = PATROL_CMD_START;
    struct patrol_output o = patrol_step(&p, &in);
    CHECK(p.state == PATROL_STATE_PATROL);
    CHECK(!o.stop && o.dir == DRIVE_DIR_FORWARD);
}

static void test_wall_following(void)
{
    struct patrol p;
    patrol_init(&p, 0);
    struct patrol_input in = open_room(0);
    in.cmd = PATROL_CMD_START;
    patrol_step(&p, &in);
    in.cmd = PATROL_CMD_NONE;
    in.range_right_mm = 400; /* drifted away from the wall */
    CHECK(patrol_step(&p, &in).dir == DRIVE_DIR_ARCTURN_WIDE_RIGHT);
    in.range_right_mm = 60; /* too close */
    CHECK(patrol_step(&p, &in).dir == DRIVE_DIR_ARCTURN_WIDE_LEFT);
}

static void test_open_space_stops_circling(void)
{
    struct patrol p;
    patrol_init(&p, 0);
    struct patrol_input in = open_room(0);
    in.cmd = PATROL_CMD_START;
    patrol_step(&p, &in);
    in.cmd = PATROL_CMD_NONE;
    in.range_right_mm = PATROL_NO_RANGE; /* middle of a big room */
    in.now_ms = 100;
    CHECK(patrol_step(&p, &in).dir == DRIVE_DIR_ARCTURN_WIDE_RIGHT); /* first try the corner */
    in.now_ms = 100 + PATROL_WALL_SEEK_MS + 50;
    CHECK(patrol_step(&p, &in).dir == DRIVE_DIR_FORWARD); /* then go find a wall */
    in.range_right_mm = PATROL_WALL_TARGET_MM;
    in.now_ms += 10;
    CHECK(patrol_step(&p, &in).dir == DRIVE_DIR_FORWARD);
    CHECK(!p.wall_lost);
}

static void test_avoid_obstacle(void)
{
    struct patrol p;
    patrol_init(&p, 0);
    struct patrol_input in = open_room(0);
    in.cmd = PATROL_CMD_START;
    patrol_step(&p, &in);
    in.cmd = PATROL_CMD_NONE;
    in.range_front_mm = 150;
    struct patrol_output o = patrol_step(&p, &in);
    CHECK(p.state == PATROL_STATE_AVOID);
    CHECK(o.dir == DRIVE_DIR_ROTATE_LEFT); /* wall is on the right */
    in.now_ms = 300;
    in.range_front_mm = 900;
    patrol_step(&p, &in);
    CHECK(p.state == PATROL_STATE_PATROL);
}

static void test_edge_has_priority(void)
{
    struct patrol p;
    patrol_init(&p, 0);
    struct patrol_input in = open_room(0);
    in.cmd = PATROL_CMD_START;
    patrol_step(&p, &in);
    in.cmd = PATROL_CMD_NONE;
    in.edge = LINE_FRONT_LEFT;
    in.now_ms = 100;
    struct patrol_output o = patrol_step(&p, &in);
    CHECK(p.state == PATROL_STATE_EDGE);
    CHECK(o.dir == DRIVE_DIR_REVERSE);
    in.edge = LINE_NONE;
    in.now_ms = 100 + PATROL_EDGE_REVERSE_MS + 10;
    o = patrol_step(&p, &in);
    CHECK(o.dir == DRIVE_DIR_ROTATE_RIGHT); /* edge was on the left, turn right */
    in.now_ms += PATROL_EDGE_TURN_MS + 10;
    patrol_step(&p, &in);
    CHECK(p.state == PATROL_STATE_PATROL);
}

static void test_hold_and_resume(void)
{
    struct patrol p;
    patrol_init(&p, 0);
    struct patrol_input in = open_room(0);
    in.cmd = PATROL_CMD_START;
    patrol_step(&p, &in);
    in.cmd = PATROL_CMD_HOLD;
    in.now_ms = 1000;
    CHECK(patrol_step(&p, &in).stop);
    CHECK(p.state == PATROL_STATE_HOLD);
    in.cmd = PATROL_CMD_NONE;
    in.now_ms = 1000 + PATROL_HOLD_MS + 1;
    patrol_step(&p, &in);
    CHECK(p.state == PATROL_STATE_PATROL);
}

static void test_hold_ignored_when_idle(void)
{
    struct patrol p;
    patrol_init(&p, 0);
    struct patrol_input in = open_room(0);
    in.cmd = PATROL_CMD_HOLD;
    patrol_step(&p, &in);
    CHECK(p.state == PATROL_STATE_IDLE);
}

static void test_investigate_full_turn(void)
{
    struct patrol p;
    patrol_init(&p, 0);
    struct patrol_input in = open_room(0);
    in.cmd = PATROL_CMD_START;
    patrol_step(&p, &in);
    in.cmd = PATROL_CMD_INVESTIGATE;
    patrol_step(&p, &in);
    CHECK(p.state == PATROL_STATE_INVESTIGATE);
    in.cmd = PATROL_CMD_NONE;
    int turning = 0;
    int looking = 0;
    for (uint32_t t = 0; t < 12000; t += 10) {
        in.now_ms = t;
        struct patrol_output o = patrol_step(&p, &in);
        if (p.state != PATROL_STATE_INVESTIGATE) {
            break;
        }
        if (o.stop) {
            looking++;
        } else {
            turning++;
        }
    }
    CHECK(p.state == PATROL_STATE_PATROL);
    CHECK(looking > turning); /* mostly standing still so the camera can see */
}

static void test_manual_times_out(void)
{
    struct patrol p;
    patrol_init(&p, 0);
    struct patrol_input in = open_room(0);
    in.cmd = PATROL_CMD_MANUAL_LEFT;
    struct patrol_output o = patrol_step(&p, &in);
    CHECK(p.state == PATROL_STATE_MANUAL && o.dir == DRIVE_DIR_ROTATE_LEFT);
    in.cmd = PATROL_CMD_NONE;
    in.now_ms = PATROL_MANUAL_TIMEOUT_MS + 1;
    CHECK(patrol_step(&p, &in).stop);
    CHECK(p.state == PATROL_STATE_IDLE);
}

static patrol_cmd_e feed(struct hub_parser *hp, const char *s)
{
    patrol_cmd_e last = PATROL_CMD_NONE;
    while (*s) {
        const patrol_cmd_e c = hub_parser_feed(hp, *s++);
        if (c != PATROL_CMD_NONE) {
            last = c;
        }
    }
    return last;
}

static void test_protocol(void)
{
    struct hub_parser hp;
    hub_parser_init(&hp);
    CHECK(feed(&hp, "START\n") == PATROL_CMD_START);
    CHECK(feed(&hp, "HOLD\r\n") == PATROL_CMD_HOLD);
    CHECK(feed(&hp, "MAN L\n") == PATROL_CMD_MANUAL_LEFT);
    CHECK(feed(&hp, "BOGUS\n") == PATROL_CMD_NONE);
    CHECK(feed(&hp, "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXSTART\n") == PATROL_CMD_NONE); /* overflow */
    CHECK(feed(&hp, "INVESTIGATE\n") == PATROL_CMD_INVESTIGATE);

    char line[HUB_TEL_MAX];
    hub_format_telemetry(line, PATROL_STATE_PATROL, 320, PATROL_NO_RANGE, 175, LINE_NONE);
    CHECK(strcmp(line, "TEL PATROL 320 65535 175 0\n") == 0);
}

int main(void)
{
    test_idle_until_start();
    test_wall_following();
    test_open_space_stops_circling();
    test_avoid_obstacle();
    test_edge_has_priority();
    test_hold_and_resume();
    test_hold_ignored_when_idle();
    test_investigate_full_turn();
    test_manual_times_out();
    test_protocol();
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("All patrol and protocol tests passed\n");
    return 0;
}
