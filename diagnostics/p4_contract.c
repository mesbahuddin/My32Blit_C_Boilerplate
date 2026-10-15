#include "engine/engine.h"
#include <stdio.h>
#include <string.h>
#ifndef BLIT_P4_ID
#define BLIT_P4_ID "p4_contract_a"
#define BLIT_P4_NUMBER 1
#endif
volatile uint32_t p4_pass_mask, p4_loaded_mask, p4_visits[2], p4_frames;
static uint32_t rumble_until;
static unsigned led_color;
static bool dimmed;
typedef struct { uint32_t tag, visits; } record_t;

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
    if (blit_set_save_identity(BLIT_P4_ID)) p4_pass_mask |= 1;
    else return;
    for (int slot = 0; slot < 2; ++slot) {
        uint32_t tag = 0x50440000u | ((uint32_t)BLIT_P4_NUMBER << 8) | (uint32_t)slot;
        record_t old = {0}, next, loaded = {0};
        bool existed = blit_load_data(&old, sizeof(old), slot);
        if (existed && old.tag == tag) p4_loaded_mask |= 1u << slot;
        else if (existed) continue;
        next = (record_t){tag, old.visits + 1};
        if (blit_save_data(&next, sizeof(next), slot) &&
            blit_load_data(&loaded, sizeof(loaded), slot) && !memcmp(&next, &loaded, sizeof(next))) {
            p4_pass_mask |= 2u << slot;
            p4_visits[slot] = loaded.visits;
        }
    }
    const char *path = "/" BLIT_P4_ID ".log";
    blit_file_t f = blit_file_open(path, BLIT_FILE_WRITE | BLIT_FILE_APPEND);
    uint32_t previous = f.size;
    bool ok = f.fh && blit_file_write(&f, 0, 2, "A\n") == 2 && blit_file_write(&f, 0, 2, "B\n") == 2;
    if (f.fh && !blit_file_close_checked(&f)) ok = false;
    f = blit_file_open(path, BLIT_FILE_READ);
    char tail[4];
    if (ok && f.fh && f.size == previous + 4 && blit_file_read(&f, previous, 4, tail) == 4 && !memcmp(tail, "A\nB\n", 4))
        p4_pass_mask |= 8;
    if (f.fh) blit_file_close(&f);
}
int update(uint32_t time) {
    (void)time;
    ++p4_frames;
    if (blit_buttons_pressed(BLIT_BUTTON_A)) led_color = (led_color + 1) % 4;
    if (blit_buttons_pressed(BLIT_BUTTON_B)) rumble_until = blit_now() + 350;
    if (blit_buttons_pressed(BLIT_BUTTON_X)) dimmed = !dimmed;
    if (blit_buttons_pressed(BLIT_BUTTON_Y)) {led_color = 0;rumble_until = 0;dimmed = false;}
    blit_LED = (blit_pen_t){led_color == 1 ? 160 : 0, led_color == 2 ? 160 : 0, led_color == 3 ? 160 : 0, 255};
    blit_vibration = rumble_until && (int32_t)(rumble_until - blit_now()) > 0 ? .6f : 0;
    blit_backlight = dimmed ? .5f : 1.0f;
    return 0;
}
static void line(const char *text, int y) {
    blit_surface_text(&blit_fb, text, &blit_minimal_font, blit_point_init(8,y), true, BLIT_ALIGN_LEFT);
}
void render(uint32_t time) {
    (void)time;
    blit_fb.pen = blit_pen_init(12,16,24,255);blit_surface_clear(&blit_fb);
    blit_fb.pen = blit_pen_init(230,230,240,255);line("P4 SAVE / OUTPUT CHECK",8);line(BLIT_P4_ID,24);
    char text[96];
    blit_fb.pen = p4_pass_mask == 15 ? blit_pen_init(80,255,100,255) : blit_pen_init(255,80,80,255);
    snprintf(text,sizeof(text),"%s mask=%02lX expected=0F",p4_pass_mask==15?"PASS":"FAIL",(unsigned long)p4_pass_mask);line(text,44);
    blit_fb.pen = blit_pen_init(230,230,240,255);
    snprintf(text,sizeof(text),"Previous slots: %02lX  Visits: %lu / %lu",(unsigned long)p4_loaded_mask,(unsigned long)p4_visits[0],(unsigned long)p4_visits[1]);line(text,64);
    snprintf(text,sizeof(text),"Frames: %lu",(unsigned long)p4_frames);line(text,80);
    line("A: cycle LED    B: rumble pulse",110);
    line("X: dim/full     Y: reset outputs",128);
    snprintf(text,sizeof(text),"LED:%u  Dim:%s",led_color,dimmed?"YES":"NO");line(text,148);
    line("HOME: exit; test other app, then relaunch",180);
    line("Both slots must retain independent visits",198);
}
