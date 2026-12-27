/*
 * The virtual OPX keeps to protocol 0.2. Talks to it over its bus functions
 * only, as an emulator would.
 *
 *   cc -std=c11 -Isdk/libopx/include -Iemulator tests/test_opx_dev.c emulator/opx_dev.c -o /tmp/t && /tmp/t
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>
#include "opx_dev.h"

static opx_dev_t d;
static int bad, count;
#define CHECK(c) do { count++; if (!(c)) { bad++; printf("line %d: %s\n", __LINE__, #c); } } while (0)

static uint16_t half(uint32_t a) { uint16_t v; return opx_dev_read(&d, &v) ? v : (uint16_t)(a & ~2u); }     /* an empty bus echoes the address */
static uint32_t rd(uint32_t o)
{
    uint32_t a = OPX_BASE + o;
    if (!opx_dev_address(&d, a)) return (a & 0xFFFF) << 16 | (a & 0xFFFF);
    uint32_t hi = half(a);
    return hi << 16 | half(a + 2);
}
static void wr(uint32_t o, uint32_t v)
{
    if (!opx_dev_address(&d, OPX_BASE + o)) return;
    opx_dev_write(&d, (uint16_t)(v >> 16)); opx_dev_write(&d, (uint16_t)v);
}
/* DMA to the N64; a new address goes out at every page boundary */
static void dma(uint8_t* to, uint32_t o, uint32_t n, uint32_t page)
{
    for (uint32_t i = 0; i < n; i += 2) {
        if (i == 0 || ((o + i) & (page - 1)) == 0) opx_dev_address(&d, OPX_BASE + o + i);
        uint16_t v = half(OPX_BASE + o + i);
        to[i] = (uint8_t)(v >> 8); to[i + 1] = (uint8_t)v;
    }
}
static uint32_t w(const uint8_t* b) { return (uint32_t)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3]; }
static void unlock(void) { wr(OPX_REG_KEY, OPX_KEY_1); wr(OPX_REG_KEY, OPX_KEY_2); }
static int locked(void) { return rd(OPX_REG_ID) != OPX_ID; }

int main(void)
{
    uint8_t b[544], c[128];
    opx_feedback_t f;

    /* nothing plugged in, then locked: the bus is empty */
    opx_dev_reset(&d);
    CHECK(!opx_dev_address(&d, OPX_BASE));
    unlock(); CHECK(locked());
    opx_dev_plug(&d, 1);
    CHECK(opx_dev_address(&d, OPX_BASE + 0xFFFC));
    CHECK(!opx_dev_address(&d, OPX_BASE + 0x10000));
    CHECK(!opx_dev_address(&d, OPX_BASE - 2));
    CHECK(rd(OPX_REG_ID) == 0x00040004);
    wr(OPX_REG_KEY, OPX_KEY_2); CHECK(locked());
    wr(OPX_REG_KEY, OPX_KEY_1); wr(OPX_REG_CONTROL, 0); wr(OPX_REG_KEY, OPX_KEY_2); CHECK(locked());
    wr(OPX_REG_KEY, OPX_KEY_1); wr(OPX_REG_KEY, OPX_KEY_1); wr(OPX_REG_KEY, OPX_KEY_2); CHECK(!locked());
    CHECK(rd(OPX_REG_ID_INV) == (uint32_t)~OPX_ID);
    CHECK(rd(OPX_REG_VERSION) >> 16 == (OPX_PROTOCOL_MAJOR << 8 | OPX_PROTOCOL_MINOR));
    CHECK(OPX_CAPS_SLOTS(rd(OPX_REG_CAPS)) == 8);
    CHECK(rd(OPX_REG_HARDWARE) == 0 && rd(OPX_REG_KEY) == 0 && rd(0x44) == 0 && rd(0x1000) == 0);
    CHECK(rd(OPX_REG_DEVICES) == 0 && rd(OPX_AREA_SNAPSHOT) == 0);
    wr(OPX_REG_KEY, OPX_KEY_LOCK); CHECK(locked());
    unlock(); CHECK(!locked());

    /* half a register write does nothing */
    opx_dev_address(&d, OPX_BASE + OPX_REG_FEEDBACK_TIMEOUT); opx_dev_write(&d, 0);
    CHECK(rd(OPX_REG_FEEDBACK_TIMEOUT) == 250);

    /* a pad with pressure on South and Up only */
    opx_info_t pad = { .type = OPX_TYPE_GAMEPAD, .link = OPX_CONN_VIRTUAL, .vendor = 0x1234, .product = 0x5678,
        .buttons = 0xF, .axes = OPX_AXIS_LX | OPX_AXIS_RT, .pressure = 1 << OPX_PRESSURE_SOUTH | 1 << OPX_PRESSURE_UP,
        .pressure_bits = 8, .feedback = OPX_FB_LARGE, .port = 3, .family = OPX_FAMILY_PLAYSTATION, .model = OPX_MODEL_PS3, .name = "TEST PAD" };
    opx_dev_time(&d, 5000);
    opx_dev_connect(&d, 2, &pad); opx_dev_publish(&d);
    CHECK(rd(OPX_REG_DEVICES) == 0x104);
    CHECK(rd(OPX_REG_STATUS) == (OPX_STATUS_READY | OPX_STATUS_CHANGED));
    wr(OPX_REG_CONTROL, OPX_CONTROL_ACK_CHANGED); CHECK(rd(OPX_REG_STATUS) == OPX_STATUS_READY);
    dma(c, OPX_AREA_INFO + 2 * 128, 128, 0x1000);
    CHECK(c[0] == 1 && c[1] == 3 && c[3] == 1 && w(c + 4) == 0x12345678 && c[11] == 0xF && c[127] == 1 && c[15] == 0x41 && c[24] == 3 && c[25] == 2 && c[26] == 2 && c[27] == 3 && c[28] == 0);
    CHECK(!memcmp(c + 64, "TEST PAD\0", 9));

    opx_record_t r = { .pad = { .buttons = OPX_BTN_SOUTH | OPX_BTN_EAST, .lx = -2, .rt = 0x8001, .pressure = { 200, 255, 0, 0, 0, 0, 7, 9, 0, 0, 1, 1 } } };
    opx_dev_report(&d, 2, &r); opx_dev_publish(&d);
    dma(b, OPX_AREA_SNAPSHOT, 544, 0x1000);
    const uint8_t* p = b + 32 + 2 * 64;
    CHECK(w(b) == 2 && w(b + 28) == 2 && w(b + 4) == 5000 && b[8] == 4);
    CHECK(p[0] == 1 && p[1] == OPX_FLAG_CONNECTED && p[3] == 1 && w(p + 4) == 3 && p[8] == 0xFF && p[9] == 0xFE && p[18] == 0x80 && p[19] == 1);
    CHECK(p[32] == 200 && p[33] == 0 && p[38] == 7 && p[39] == 0 && p[42] == 0);      /* no pressure outside the mask */
    CHECK(w(p + 56) == 5000 && p[61] == 1);
    CHECK(b[32] == 0);

    /* a snapshot stays whole while new ones arrive, also over page boundaries */
    for (uint32_t i = 0; i < 544; i += 2) {
        if (i % 64 == 0) opx_dev_address(&d, OPX_BASE + OPX_AREA_SNAPSHOT + i);
        uint16_t v = half(0); b[i] = (uint8_t)(v >> 8); b[i + 1] = (uint8_t)v;
        r.pad.buttons = i; opx_dev_report(&d, 2, &r); opx_dev_publish(&d);
    }
    CHECK(w(b) == 2 && w(b + 28) == 2 && w(p + 4) == 3);
    CHECK(rd(OPX_AREA_SNAPSHOT + 28) == 2 && rd(OPX_REG_SEQUENCE) == 274);
    CHECK(rd(OPX_AREA_SNAPSHOT) == 274 && rd(OPX_AREA_SNAPSHOT + 28) == 274);

    /* feedback: nothing before GO, whole at GO, gone when the game goes quiet */
    wr(OPX_AREA_FEEDBACK + 2 * 64, 0xFFFF1234);
    CHECK(!opx_dev_feedback(&d, 2, &f) && rd(OPX_AREA_FEEDBACK + 2 * 64) == 0);
    wr(OPX_REG_FEEDBACK_GO, 4);
    CHECK(opx_dev_feedback(&d, 2, &f) && f.large == 0xFFFF && f.small == 0x1234 && !opx_dev_feedback(&d, 2, &f));
    opx_dev_time(&d, 5000 + 249999); CHECK(!opx_dev_feedback(&d, 2, &f));
    opx_dev_time(&d, 5000 + 250000); CHECK(opx_dev_feedback(&d, 2, &f) && f.large == 0);
    wr(OPX_REG_FEEDBACK_TIMEOUT, 0xFFFFFFFF); CHECK(rd(OPX_REG_FEEDBACK_TIMEOUT) == 1000);
    wr(OPX_REG_FEEDBACK_TIMEOUT, 0); CHECK(rd(OPX_REG_FEEDBACK_TIMEOUT) == 250);
    wr(OPX_REG_FEEDBACK_GO, 5);                                             /* slot 0 is empty */
    CHECK(rd(OPX_REG_ERROR) == OPX_ERROR_FEEDBACK_SLOT && rd(OPX_REG_STATUS) & OPX_STATUS_ERROR);
    CHECK(opx_dev_feedback(&d, 2, &f) && f.large == 0xFFFF && !opx_dev_feedback(&d, 0, &f));
    wr(OPX_REG_CONTROL, OPX_CONTROL_ACK_ERROR | OPX_CONTROL_STOP);
    CHECK(rd(OPX_REG_ERROR) == 0 && opx_dev_feedback(&d, 2, &f) && f.large == 0);

    /* time wraps without cutting feedback short */
    opx_dev_time(&d, 0xFFFFFF00u); wr(OPX_REG_FEEDBACK_GO, 4); opx_dev_feedback(&d, 2, &f);
    opx_dev_time(&d, 0x100); CHECK(!opx_dev_feedback(&d, 2, &f));

    /* every way out stops the motors: lock, reset, unplugging the pad, unplugging OPX */
    wr(OPX_REG_KEY, OPX_KEY_LOCK); CHECK(opx_dev_feedback(&d, 2, &f) && f.large == 0);
    unlock(); wr(OPX_REG_FEEDBACK_GO, 4); CHECK(opx_dev_feedback(&d, 2, &f) && f.large == 0);      /* unlock clears what was written */
    wr(OPX_AREA_FEEDBACK + 128, 0xFFFF0000); wr(OPX_REG_FEEDBACK_GO, 4); opx_dev_feedback(&d, 2, &f); CHECK(f.large == 0xFFFF);
    opx_dev_reset(&d); CHECK(locked() && opx_dev_feedback(&d, 2, &f) && f.large == 0);
    unlock(); CHECK(rd(OPX_REG_STATUS) & OPX_STATUS_CHANGED && rd(OPX_REG_DEVICES) == 0x104);
    wr(OPX_AREA_FEEDBACK + 128, 0xFFFF0000); wr(OPX_REG_FEEDBACK_GO, 4); opx_dev_feedback(&d, 2, &f);
    opx_dev_disconnect(&d, 2); CHECK(opx_dev_feedback(&d, 2, &f) && f.large == 0);
    opx_dev_publish(&d); dma(b, OPX_AREA_SNAPSHOT, 544, 0x1000); CHECK(b[8] == 0 && w(p) == 0 && w(p + 4) == 0);
    CHECK(rd(OPX_AREA_INFO + 256) == 0);
    opx_dev_connect(&d, 2, &pad); opx_dev_publish(&d); dma(b, OPX_AREA_SNAPSHOT, 544, 0x1000);
    CHECK(p[3] == 2 && p[61] == 0);                                         /* second connection, no report yet */

    /* the other kinds of device */
    opx_info_t other = { .type = OPX_TYPE_KEYBOARD };
    opx_record_t k = { 0 }; k.keys[0x2C / 8] = 1 << (0x2C & 7);
    opx_dev_connect(&d, 0, &other); opx_dev_report(&d, 0, &k);
    other.type = OPX_TYPE_MOUSE; opx_record_t m = { .mouse = { 1, -5, 70000, 2 } };
    opx_dev_connect(&d, 1, &other); opx_dev_report(&d, 1, &m);
    other.type = OPX_TYPE_OTHER; opx_record_t o = { 0 }; o.other.axis[11] = -32768;
    opx_dev_connect(&d, 7, &other); opx_dev_report(&d, 7, &o);
    opx_dev_publish(&d); dma(b, OPX_AREA_SNAPSHOT, 544, 0x1000);
    CHECK(b[32 + 4 + 5] == 0x10 && w(b + 96 + 8) == 0xFFFFFFFB && w(b + 96 + 12) == 70000 && w(b + 96 + 16) == 2 && b[480 + 30] == 0x80);
    CHECK(rd(OPX_REG_DEVICES) == 0x487);

    opx_dev_report(&d, 3, &r); opx_dev_report(&d, -1, &r); opx_dev_connect(&d, 8, &pad);           /* no such device or slot */
    CHECK(rd(OPX_REG_DEVICES) == 0x487);
    printf("%d of %d checks passed\n", count - bad, count);
    return bad != 0;
}
