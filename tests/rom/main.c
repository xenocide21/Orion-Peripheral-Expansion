/*
 * OPX test ROM: checks protocol 0.1 from the N64's side, then shows live what
 * the connected devices send. It talks to the registers directly, so that it
 * tests the device and not a library.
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
#include "opx_protocol.h"

#define PI_STATUS   ((volatile uint32_t*)0xA4600010)
#define PI_DOM2     ((volatile uint32_t*)0xA4600024)       /* latency, pulse width, page size, release */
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
static void send(const void* from, uint32_t offset, int size)
{
    data_cache_hit_writeback((void*)from, size);
    dma_write_raw_async(from, OPX_BASE + offset, size);
    dma_wait();
}
static void unlock(void) { wr(OPX_REG_KEY, OPX_KEY_1); wr(OPX_REG_KEY, OPX_KEY_2); }
static bool present(void) { return rd(OPX_REG_ID) == OPX_ID && rd(OPX_REG_ID_INV) == OPX_ID_INV; }

static opx_snapshot_t snap __attribute__((aligned(16)));
static opx_info_t info[OPX_SLOTS] __attribute__((aligned(16)));
static opx_feedback_t feedback __attribute__((aligned(16)));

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
    const opx_info_t* d = &info[s];
    const opx_record_t* r = &snap.slot[s];
    static const char* types[] = { "none", "gamepad", "wheel", "keyboard", "mouse", "flight", "other" };
    printf("%d %.32s\n  %s, buttons %08lx, report %u\n", s + 1, d->name, d->type < 7 ? types[d->type] : "?", r->pad.buttons, r->report_count);
    if (d->type != OPX_TYPE_GAMEPAD && d->type != OPX_TYPE_WHEEL) return;
    printf("  L %6d %6d  R %6d %6d\n  triggers %5u %5u\n", r->pad.lx, r->pad.ly, r->pad.rx, r->pad.ry, r->pad.lt, r->pad.rt);
    if (d->axes & OPX_AXIS_STEER) printf("  steer %6d gas %5u brake %5u\n", r->pad.steer, r->pad.accel, r->pad.brake);
    if (!d->pressure) { printf("  pressure: not supported\n"); return; }
    printf("  pressure");
    for (int i = 0; i < OPX_PRESSURE_COUNT; i++) if (d->pressure >> i & 1) printf(" %d", r->pad.pressure[i]); else printf(" -");
    printf("\n");
}

int main(void)
{
    /* the bus timing of a save chip */
    PI_DOM2[0] = 0x05; PI_DOM2[1] = 0x0C; PI_DOM2[2] = 0x0D; PI_DOM2[3] = 0x02;
    console_init();
    console_set_render_mode(RENDER_MANUAL);
    console_clear();
    unlock();
    bool found = present();
    if (found) self_test();
    console_render();
    if (failed) wait_ms(3000);

    uint32_t seen = 0xFFFFFFFF;
    while (1) {
        console_clear();
        if (!found) {
            printf("OPX TEST\n\nNo OPX found.\n");
            console_render();
            unlock(); found = present();
            if (found) self_test();
            continue;
        }
        uint32_t v = rd(OPX_REG_VERSION), us = rd(OPX_REG_TIME);
        fetch(&snap, OPX_AREA_SNAPSHOT, sizeof snap);
        us = rd(OPX_REG_TIME) - us;
        uint32_t now = 0;
        for (int s = 0; s < OPX_SLOTS; s++) now = now * 31 + snap.slot[s].connection * 2 + (snap.header.connected >> s & 1);
        if (now != seen) { fetch(info, OPX_AREA_INFO, sizeof info); seen = now; }

        printf("OPX TEST   protocol %lu.%lu  %s\n", v >> 24, v >> 16 & 0xFF, rd(OPX_REG_HARDWARE) ? "hardware" : "virtual");
        printf("checks: %d passed, %d failed   read %lu us\n\n", passed, failed, us);
        int shown = 0;
        for (int s = 0; s < OPX_SLOTS && shown < 3; s++) if (snap.header.connected >> s & 1) { show(s); shown++; }
        if (!shown) printf("Press a button on a controller.\n");
        else printf("\nThe right trigger is the motor.\n");
        console_render();

        for (int s = 0; s < OPX_SLOTS; s++) {
            if (!(snap.header.connected >> s & 1) || snap.slot[s].type != OPX_TYPE_GAMEPAD) continue;
            memset(&feedback, 0, sizeof feedback);
            feedback.large = feedback.small = snap.slot[s].pad.rt;
            if (s == 0 && strstr(info[0].name, "OPX SELFTEST")) { feedback.trigger_left = passed * 1000; feedback.trigger_right = failed * 1000; }
            send(&feedback, OPX_AREA_FEEDBACK + s * 64, sizeof feedback);
            wr(OPX_REG_FEEDBACK_GO, 1u << s);
        }
    }
}
