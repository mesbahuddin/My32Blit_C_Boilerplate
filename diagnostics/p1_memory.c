#include "engine/engine.h"
#include <stdint.h>
#include <stdio.h>
#include <limits.h>

volatile uint32_t ordinary_data = 0x11223344;
volatile uint32_t ordinary_bss;
volatile uint32_t HOT_DATA hot_data = 0x55667788;
volatile uint32_t HOT_BSS hot_bss;
volatile uint32_t D2_DATA d2_data = 0x99aabbcc;
volatile uint32_t D2_BSS d2_bss;

/* Retained while running for SWD inspection; startup clears on every launch.
 * Bits: 0..5 normal/HOT/D2 initial values, 6 heap boundary checks. */
volatile uint32_t p1_pass_mask;
volatile uint32_t p1_frames;
volatile uint32_t p1_seen_buttons;

extern char __heap_start, __heap_end;
extern void *_sbrk(int increment);

static bool check_heap(void) {
    uintptr_t initial = (uintptr_t)_sbrk(0);
    uintptr_t lo = (uintptr_t)&__heap_start, hi = (uintptr_t)&__heap_end;
    if (initial < lo || initial > hi) return false;
    int remaining = (int)(hi - initial);
    bool ok = (uintptr_t)_sbrk(remaining) == initial;
    ok = (_sbrk(1) == (void *)-1) && ok;
    ok = ((uintptr_t)_sbrk(0) == hi) && ok;
    ok = ((uintptr_t)_sbrk(-remaining) == hi) && ok;
    ok = (_sbrk(-(int)(initial - lo) - 1) == (void *)-1) && ok;
    ok = (_sbrk(INT_MIN) == (void *)-1) && ok;
    ok = (_sbrk(INT_MAX) == (void *)-1) && ok;
    return (uintptr_t)_sbrk(0) == initial && ok;
}

void init(uint32_t time) {
    (void)time;
    if (ordinary_data == 0x11223344) p1_pass_mask |= 1u;
    if (ordinary_bss == 0) p1_pass_mask |= 2u;
    if (hot_data == 0x55667788) p1_pass_mask |= 4u;
    if (hot_bss == 0) p1_pass_mask |= 8u;
    if (d2_data == 0x99aabbcc) p1_pass_mask |= 16u;
    if (d2_bss == 0) p1_pass_mask |= 32u;
    if (check_heap()) p1_pass_mask |= 64u;

    /* Make the next launch depend on startup actually reinitializing RAM. */
    ordinary_data = ordinary_bss = hot_data = hot_bss = d2_data = d2_bss = 0xa5a5a5a5;
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
}

int update(uint32_t time) {
    (void)time;
    p1_seen_buttons |= blit_buttons.state;
    return 0;
}

static void line(const char *message, int y) {
    blit_surface_text(&blit_fb, message, &blit_minimal_font,
        blit_point_init(8, y), true, BLIT_ALIGN_LEFT);
}

void render(uint32_t time) {
    (void)time;
    ++p1_frames;
    blit_fb.pen = blit_pen_init(12, 16, 24, 255);
    blit_surface_clear(&blit_fb);
    blit_fb.pen = blit_pen_init(255, 255, 255, 255);
    line("P1 MEMORY / STARTUP CHECK", 8);
    blit_fb.pen = p1_pass_mask == 127 ? blit_pen_init(80, 255, 100, 255)
                                    : blit_pen_init(255, 80, 80, 255);
    char text[96];
    snprintf(text, sizeof(text), "%s  mask=%02lX expected=7F",
        p1_pass_mask == 127 ? "PASS" : "FAIL", (unsigned long)p1_pass_mask);
    line(text, 30);
    blit_fb.pen = blit_pen_init(255, 255, 255, 255);
    line("Normal / HOT / D2 init + heap bounds", 50);
    snprintf(text, sizeof(text), "Frames: %lu", (unsigned long)p1_frames);
    line(text, 70);
    snprintf(text, sizeof(text), "Buttons: %03lX  Seen: %03lX",
        (unsigned long)blit_buttons.state, (unsigned long)p1_seen_buttons);
    line(text, 90);
    snprintf(text, sizeof(text), "Stick x/y: %d / %d",
        (int)(blit_joystick.x * 1000), (int)(blit_joystick.y * 1000));
    line(text, 110);
    snprintf(text, sizeof(text), "Battery: %d mV", (int)(blit_battery_voltage * 1000));
    line(text, 130);
    line("Exit with HOME, then launch again.", 170);
    line("Both launches must show PASS / 7F.", 190);
}
