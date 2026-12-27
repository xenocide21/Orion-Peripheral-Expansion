/*
 * OPX test ROM: checks protocol 0.2 from the N64's side, then shows live what
 * the connected devices send. The checks talk to the registers directly, so that
 * they test the device and not a library. The live part uses libopx.
 *
 * For automatic tests: if the device in slot 0 has "OPX SELFTEST" in its name,
 * the ROM reports to it over feedback: left trigger motor = 1000 x checks
 * passed, right trigger motor = 1000 x checks failed. The large motor always
 * echoes the right trigger.
 *
 * SPDX-License-Identifier: MIT
 */
#include <libdragon.h>
#include <string.h>
#include "opx.h"

#define PI_STATUS   ((volatile uint32_t*)0xA4600010)
#define NETCART     0x1FE00000

static uint32_t rd(uint32_t reg) { return io_read(OPX_BASE + reg); }
static void bus_write(uint32_t address, uint32_t value)
{
    io_write(address, value);
    while (*PI_STATUS & 3) {}       /* leave the bus idle: libdragon's kernel can otherwise wait for an interrupt that never comes */
}
static void wr(uint32_t reg, uint32_t value) { bus_write(OPX_BASE + reg, value); }

/* not dma_read() and dma_write(): they force the address above 0x10000000 */
static void fetch(void* to, uint32_t offset, int size)
{
    data_cache_hit_writeback_invalidate(to, size);
    dma_read_async(to, OPX_BASE + offset, size);
    dma_wait();
}
static void unlock(void) { wr(OPX_REG_KEY, OPX_KEY_1); wr(OPX_REG_KEY, OPX_KEY_2); }
static bool present(void) { return rd(OPX_REG_ID) == OPX_ID && rd(OPX_REG_ID_INV) == OPX_ID_INV; }

static opx_snapshot_t snap __attribute__((aligned(16)));
static opx_info_t info[OPX_SLOTS] __attribute__((aligned(16)));

static int passed, failed;
static void check(bool ok, const char* what)
{
    if (ok) passed++; else failed++;
    if (!ok) printf("FAILED: %s\n", what);
}

static void self_test(void)
{
    /* a locked OPX does not answer; an empty bus gives the address back */
    wr(OPX_REG_KEY, OPX_KEY_LOCK);
    check(rd(OPX_REG_ID) == ((OPX_REG_ID << 16) | OPX_REG_ID), "silent while locked");
    wr(OPX_REG_KEY, OPX_KEY_2);
    check(!present(), "second key alone does not unlock");
    unlock();
    check(present(), "unlocks");
    if (!present()) return;
    check(rd(OPX_REG_VERSION) >> 24 == OPX_PROTOCOL_MAJOR, "known major version");
    check(OPX_CAPS_SLOTS(rd(OPX_REG_CAPS)) == OPX_SLOTS, "eight slots");
    check(rd(OPX_REG_STATUS) & OPX_STATUS_READY, "ready");
    check(rd(0x3F00) == 0, "reserved area reads 0");

    /* the cartridge is still there, and is not disturbed by OPX */
    uint32_t rom = io_read(0x10000000);
    check(rom >> 24 == 0x80, "cartridge readable next to OPX");
    check(rd(OPX_REG_ID) == OPX_ID, "OPX readable after the cartridge");

    /* time runs like the console's own clock */
    uint32_t t0 = rd(OPX_REG_TIME); uint64_t c0 = get_ticks();
    uint32_t s0 = rd(OPX_REG_SEQUENCE);
    wait_ms(200);
    uint32_t t = rd(OPX_REG_TIME) - t0; uint32_t c = TICKS_TO_US(get_ticks() - c0);
    check(t > c - c / 50 && t < c + c / 50, "clock within 2 percent");
    check(rd(OPX_REG_SEQUENCE) != s0, "new snapshots arrive");

    /* one read is one moment */
    bool whole = true, forward = true, known = true;
    uint32_t last = 0;
    for (int i = 0; i < 500; i++) {
        fetch(&snap, OPX_AREA_SNAPSHOT, sizeof snap);
        whole &= snap.header.sequence == snap.header.sequence_end;
        forward &= i == 0 || (int32_t)(snap.header.sequence - last) >= 0;
        for (int s = 0; s < OPX_SLOTS; s++) known &= (snap.header.connected >> s & 1) == (snap.slot[s].type != OPX_TYPE_NONE);
        last = snap.header.sequence;
        wait_ticks(TICKS_FROM_US(300));
    }
    check(whole, "snapshot is whole");
    check(forward, "snapshots never go back");
    check(known, "connected bits match the records");
    uint32_t seq = rd(OPX_AREA_SNAPSHOT);
    check(rd(OPX_AREA_SNAPSHOT + 28) == seq, "whole when read by the CPU");
    fetch(&snap, OPX_AREA_SNAPSHOT, 96);
    check(snap.header.sequence == snap.header.sequence_end, "whole when read in part");

    /* information, and no pressure that the device does not have */
    fetch(info, OPX_AREA_INFO, sizeof info);
    fetch(&snap, OPX_AREA_SNAPSHOT, sizeof snap);
    bool same = true, honest = true;
    for (int s = 0; s < OPX_SLOTS; s++) {
        same &= info[s].connection == info[s].connection_end && info[s].type == snap.slot[s].type;
        if (info[s].type != OPX_TYPE_GAMEPAD && info[s].type != OPX_TYPE_WHEEL) continue;
        for (int i = 0; i < 12; i++) honest &= info[s].pressure >> i & 1 || snap.slot[s].pad.pressure[i] == 0;
    }
    bool asked = opx_missing(OPX_SLOTS, &(opx_need_t){0}) == OPX_MISSING_DEVICE, named = true;
    for (int s = 0; s < OPX_SLOTS; s++) {
        const opx_info_t* d = opx_get_device_info(s);
        if (!d) { asked &= opx_missing(s, &(opx_need_t){0}) == OPX_MISSING_DEVICE; continue; }
        const uint16_t mine[] = { 0xFFFE, d->model, 0 }, other[] = { 0xFFFE, 0 };
        opx_need_t all = { .type = d->type, .family = d->family, .axes = d->axes, .buttons = d->buttons, .pressure = d->pressure, .feedback = d->feedback,
                           .models = d->model ? mine : NULL };
        opx_need_t more = { .axes = ~d->axes, .buttons = ~d->buttons, .pressure = ~d->pressure, .models = other };
        asked &= opx_missing(s, &all) == 0 && opx_find(&all, s) == s
              && opx_missing(s, &more) == (OPX_MISSING_AXES | OPX_MISSING_BUTTONS | OPX_MISSING_PRESSURE | OPX_MISSING_MODEL);
        for (int b = 0; b < 32; b++) named &= opx_button_name(s, 1u << b)[0] != 0;
        named &= d->family <= OPX_FAMILY_NINTENDO && (!d->model || d->family);
    }
    check(asked, "what a game asks for");
    check(named, "button names");
    check(same, "information matches the snapshot");
    check(honest, "no pressure outside the mask");

    /* limits, errors, stop */
    wr(OPX_REG_FEEDBACK_TIMEOUT, 100000);
    check(rd(OPX_REG_FEEDBACK_TIMEOUT) == OPX_TIMEOUT_MAX, "feedback timeout has a limit");
    wr(OPX_REG_FEEDBACK_TIMEOUT, 0);
    check(rd(OPX_REG_FEEDBACK_TIMEOUT) == OPX_TIMEOUT_DEFAULT, "feedback timeout cannot be turned off");
    uint32_t empty = ~rd(OPX_REG_DEVICES) & 0xFF;
    if (empty) {
        wr(OPX_REG_FEEDBACK_GO, empty & -empty);
        check(rd(OPX_REG_ERROR) == OPX_ERROR_FEEDBACK_SLOT, "error for an empty slot");
        wr(OPX_REG_CONTROL, OPX_CONTROL_ACK_ERROR);
        check(!(rd(OPX_REG_STATUS) & OPX_STATUS_ERROR), "error clears");
    }
    wr(OPX_REG_KEY, OPX_KEY_LOCK);
    check(!present(), "locks again");

    /* next to a NetCart, if there is one */
    bus_write(NETCART, 0x4E455443); bus_write(NETCART, 0x41525433);
    if (io_read(NETCART + 4) == 0x4E455443) {
        check(!present(), "NetCart's key does not unlock OPX");
        unlock();
        check(present() && io_read(NETCART + 4) == 0x4E455443, "OPX and NetCart answer side by side");
        bus_write(NETCART, 0xFFFFFFFF);
        check(present() && io_read(NETCART + 4) != 0x4E455443, "locking NetCart leaves OPX alone");
    }
    unlock();
    check(present(), "unlocks a second time");
}

static void show(int s)
{
    const opx_info_t* d = opx_get_device_info(s);
    const opx_record_t* r = opx_get_device(s);
    static const char* types[] = { "none", "gamepad", "wheel", "keyboard", "mouse", "flight", "other" };
    printf("%d %.32s\n  %s, buttons %08lx, report %u, N64 port %u\n", s + 1, d->name, d->type < 7 ? types[d->type] : "?", r->pad.buttons, r->report_count, opx_get_n64_port(s));
    if (d->type != OPX_TYPE_GAMEPAD && d->type != OPX_TYPE_WHEEL) return;
    printf("  model %04x, %04x:%04x, pressed:", d->model, d->vendor, d->product);
    for (int b = 0; b < 18; b++) if (opx_get_button(s, 1u << b)) printf(" %s", opx_button_name(s, 1u << b));
    printf("\n  L %6d %6d  R %6d %6d\n  triggers %5u %5u\n", r->pad.lx, r->pad.ly, r->pad.rx, r->pad.ry, r->pad.lt, r->pad.rt);
    if (d->axes & OPX_AXIS_STEER) printf("  steer %6d gas %5u brake %5u\n", r->pad.steer, r->pad.accel, r->pad.brake);
    if (!d->pressure) { printf("  pressure: not supported\n"); return; }
    printf("  pressure");
    for (int i = 0; i < OPX_PRESSURE_COUNT; i++) {
        int p = opx_get_pressure(s, i);
        if (p != OPX_NOT_SUPPORTED) printf(" %d", p); else printf(" -");
    }
    printf("\n");
}

int main(void)
{
    console_init();
    console_set_render_mode(RENDER_MANUAL);
    console_clear();
    if (opx_init()) { self_test(); opx_init(); }
    console_render();
    if (failed) wait_ms(3000);

    while (1) {
        console_clear();
        if (!opx_detect()) {
            printf("OPX TEST\n\nNo OPX found.\n");
            console_render();
            if (opx_init()) { passed = failed = 0; self_test(); opx_init(); }
            continue;
        }
        uint32_t v = opx_get_version(), us = rd(OPX_REG_TIME);
        opx_poll();
        us = rd(OPX_REG_TIME) - us;

        printf("OPX TEST   protocol %lu.%lu  %s\n", v >> 24, v >> 16 & 0xFF, rd(OPX_REG_HARDWARE) ? "hardware" : "virtual");
        printf("checks: %d passed, %d failed   read %lu us\n\n", passed, failed, us);
        int shown = 0;
        for (int s = 0; s < OPX_SLOTS && shown < 3; s++) if (opx_connected(s)) { show(s); shown++; }
        if (!shown) printf("Press a button on a controller.\n");
        else printf("\nThe right trigger is the motor.\n");
        console_render();

        for (int s = opx_find_device(OPX_TYPE_GAMEPAD, 0); s >= 0; s = opx_find_device(OPX_TYPE_GAMEPAD, s + 1)) {
            uint16_t motor = opx_get_axis(s, OPX_AXIS_RT);
            opx_feedback_t f = { .large = motor, .small = motor };
            if (s == 0 && strstr(opx_get_device_info(0)->name, "OPX SELFTEST")) { f.trigger_left = passed * 1000; f.trigger_right = failed * 1000; }
            opx_set_force_feedback(s, &f);
        }
    }
}
