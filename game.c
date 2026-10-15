/**
 * @file    game.c
 * @brief   Comprehensive pure-C 32blit SDK Playground & Interactive Dashboard.
 * @details This application demonstrates the core features of the 32blit C SDK:
 *          - Dynamic Screen Resolution Toggling (LORES 160x120 vs HIRES 320x240)
 *          - Performance Profiling (Custom lightweight timer tracker)
 *          - Vector Graphics Rendering (rectangles, circles, triangles, lines, and custom stars)
 *          - Sprite Transformations (drawing, rotating, and scaling packed binary PNG assets)
 *          - Audio Synthesizer (envelope manipulation, ADSR, filters, and note playback)
 *          - Oscilloscope Simulation (real-time animated visual representation of synthesizers)
 *          - Built-in Particle Generator (C API-based lightweight particle updates)
 *          - Accelerometer Integrations (3D LIS3DH tilt sensor gravity simulation)
 *          - Telemetry Monitors (battery sensor, button states, analog stick grid plot)
 *          - Persistent Save/Load & File System I/O (Saves API + FAT32 SD card file read/write)
 * 
 *          Optimized for STM32 Cortex-M7 hardware using performance memory sections.
 * 
 * @author  Antigravity
 * @date    2026-06-15
 */

#include "engine/engine.h"
#include "logger/logger.h"
#include "assets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* --- Dynamic Layout Scaling Helpers ---
 * Since the user can toggle between LORES (160x120) and HIRES (320x240) in real-time,
 * we write layout math dynamically. These helper functions scale coordinates from
 * a standard 160x120 reference coordinate system to the active framebuffer dimensions.
 */
static inline int sc_x(int x) {
    return (x * blit_fb.bounds.w) / 160;
}

static inline int sc_y(int y) {
    return (y * blit_fb.bounds.h) / 120;
}

/* --- Navigation & State Management --- */
#define NUM_TABS 6
static int current_tab = 0;
static blit_screen_mode_t current_mode = BLIT_SCREEN_MODE_LORES;
static bool show_profiler = false;

/* --- Custom Lightweight Performance Profiler variables --- */
static uint32_t logic_duration = 0;
static uint32_t render_duration = 0;
static uint32_t last_fps_update = 0;
static uint32_t frame_count = 0;
static uint32_t current_fps = 0;
static uint32_t frame_interval_ms, peak_frame_interval_ms, previous_render_ms;
static bool have_previous_render;
static blit_heap_diagnostics_t heap_diagnostics;
static blit_runtime_diagnostics_t runtime_diagnostics;
static bool runtime_available;
static uint32_t diagnostics_time;
static void *diagnostic_block;
static void *volatile diagnostic_probe;
static volatile size_t diagnostic_request = SIZE_MAX;

static void update_diagnostics(uint32_t time) {
    if (blit_buttons_pressed(BLIT_BUTTON_A) && !diagnostic_block) diagnostic_block = malloc(512);
    if (blit_buttons_pressed(BLIT_BUTTON_B)) { free(diagnostic_block); diagnostic_block = NULL; }
    if (blit_buttons_pressed(BLIT_BUTTON_X)) {
        diagnostic_probe = malloc(diagnostic_request);
        free(diagnostic_probe);
        diagnostic_probe = NULL;
    }
    if (blit_buttons_pressed(BLIT_BUTTON_Y)) {
        int16_t samples[256];
        for (unsigned i = 0; i < 256; ++i) samples[i] = i % 50 < 25 ? 2000 : -2000;
        blit_audio_pcm_push(samples, 256);
    }
    if (time - diagnostics_time >= 100) {
        blit_get_heap_diagnostics(&heap_diagnostics);
        runtime_available = blit_get_runtime_diagnostics(&runtime_diagnostics, sizeof(runtime_diagnostics));
        diagnostics_time = time;
    }
}
static void diagnostic_line(int row, const char *text) {
    blit_surface_text(&blit_fb, text, &blit_minimal_font,
                      blit_point_init(sc_x(4), sc_y(18 + row * 8)), true, BLIT_ALIGN_LEFT);
}
static void render_diagnostics(void) {
    char text[80];
    blit_fb.pen = blit_pen_init(190, 230, 240, 255);
    snprintf(text, sizeof(text), "App brk %lu/%lu", (unsigned long)heap_diagnostics.state.committed, (unsigned long)heap_diagnostics.state.capacity); diagnostic_line(0, text);
    snprintf(text, sizeof(text), "Peak %lu Reserve %lu", (unsigned long)heap_diagnostics.state.peak_committed, (unsigned long)heap_diagnostics.state.uncommitted); diagnostic_line(1, text);
    snprintf(text, sizeof(text), "Alloc %lu Free %lu", (unsigned long)heap_diagnostics.allocated_bytes, (unsigned long)heap_diagnostics.free_arena_bytes); diagnostic_line(2, text);
    if (heap_diagnostics.flags & BLIT_HEAP_ALLOC_FAILURES)
        snprintf(text, sizeof(text), "Fail %lu Sbrk %lu", (unsigned long)heap_diagnostics.allocation_failures, (unsigned long)heap_diagnostics.state.break_failures);
    else snprintf(text, sizeof(text), "Alloc tracking unavailable");
    diagnostic_line(3, text);
    if (runtime_available) {
        snprintf(text, sizeof(text), "Largest N/A FW brk %lu", (unsigned long)runtime_diagnostics.firmware_heap.state.committed); diagnostic_line(4, text);
        snprintf(text, sizeof(text), "PCM %lu/%lu peak %lu", (unsigned long)runtime_diagnostics.pcm.fill, (unsigned long)runtime_diagnostics.pcm.capacity, (unsigned long)runtime_diagnostics.pcm.peak_fill); diagnostic_line(5, text);
        snprintf(text, sizeof(text), "Empty %lu Drop %lu", (unsigned long)runtime_diagnostics.pcm.empty_events, (unsigned long)runtime_diagnostics.pcm.dropped); diagnostic_line(6, text);
    } else {
        diagnostic_line(4, "Largest free block: N/A");
        diagnostic_line(5, "Runtime needs firmware 1.2");
    }
    snprintf(text, sizeof(text), "FPS %lu F%lu Max%lu ms", (unsigned long)current_fps, (unsigned long)frame_interval_ms, (unsigned long)peak_frame_interval_ms); diagnostic_line(7, text);
    snprintf(text, sizeof(text), "Logic %lu Render %lu ms", (unsigned long)logic_duration, (unsigned long)render_duration); diagnostic_line(8, text);
    diagnostic_line(9, "A:512 B:free X:fail");
    diagnostic_line(10, "Y: PCM burst");
}

/* --- Asset Surfaces ---
 * Standard 32blit graphics require loading raw binary assets compiled from assets.yml
 * into blit_surface_t memory. The spritesheet bounds are initialized upon load.
 */
static blit_surface_t bg_surface;
static blit_surface_t icon_surface;

/* --- Easing Tweens (Tab 0) ---
 * Tweens automate time-dependent animations. We configure a sine-wave based breathing/pulse
 * and a linear screen panning banner, both registering to the global updater.
 */
static blit_tween_t pulse_tween;
static blit_tween_t banner_tween;
static float rot_angle = 0.0f; // Vector star rotation angle

/* --- Audio Synthesizer Settings (Tab 1) ---
 * The 32blit mixer features an 8-channel ADSR synthesizer.
 * Channel 0 is manipulated directly by configuring the audio channel struct.
 */
static uint16_t active_waveform = BLIT_WAVEFORM_SQUARE;
static const char *waveform_names[] = {"SQUARE", "SINE", "SAW", "TRIANGLE", "NOISE"};
static int waveform_index = 0;

static uint32_t active_frequency = 440;
static uint32_t adsr_release_ms = 200;
static float synth_phase = 0.0f; // Phase track for oscilloscope animation

/**
 * @brief  Triggers a synthesizer note on audio Channel 0.
 * @param  frequency    Frequency in Hertz (Hz).
 * @param  duration_ms  ADSR Release time in milliseconds.
 */
static void play_synth_note(uint32_t frequency, uint16_t duration_ms) {
    blit_audio_channel_t *c = &blit_channels[0];
    c->waveforms = active_waveform;
    c->frequency = frequency;
    c->volume = 0x8000;         // ~50% volume for clear audibility

    c->attack_ms = 10;          // Fast attack
    c->decay_ms = duration_ms;  // Decay over duration
    c->sustain = 0;             // Decay to silence (no infinite drone)
    c->release_ms = 50;
    
    // Enable simple low-pass filter mapping
    c->filter_enable = true;
    c->filter_cutoff_frequency = 1800; // Limit high-frequency buzz
    
    blit_audio_channel_trigger_attack(c);
}


/* --- Built-in Particle Generator Configuration (Tab 2) ---
 * We implement the SDK's official blit_particle_generator_t (from engine/particle.h).
 * Fast physics arrays are marked with HOT_DATA to allocate them in DTCM RAM.
 */
#define MAX_PARTICLES 60
static blit_particle_generator_t particle_gen;
static HOT_DATA float haptic_vibration_decay = 0.0f;
static HOT_DATA blit_pen_t rgb_led_fade = {0, 0, 0, 255};

/**
 * @brief  Callback function executed by the SDK particle generator when spawning a particle.
 * @param  p   Pointer to the particle structure being initialized.
 */
static void my_particle_generate_cb(blit_particle_t *p) {
    // Spawn particles near the center of the viewport
    p->pos = blit_vec2_init((float)(blit_fb.bounds.w / 2), (float)(blit_fb.bounds.h / 2));
    
    // Assign a random radial velocity vector using the hardware-seeded random generator
    float angle = ((float)blit_random() / 4294967295.0f) * 2.0f * 3.14159f;
    float speed = 15.0f + ((float)blit_random() / 4294967295.0f) * 45.0f;
    p->vel = blit_vec2_init(cosf(angle) * speed, sinf(angle) * speed);
}

/**
 * @brief  Spawns an explosive burst of particles and triggers haptic/LED signals.
 */
static void spawn_particle_burst(void) {
    if (!particle_gen.particles) return;
    
    int spawned = 0;
    for (uint32_t i = 0; i < particle_gen.max_particles && spawned < 25; i++) {
        if (!particle_gen.particles[i].active) {
            particle_gen.particles[i].active = true;
            particle_gen.particles[i].age_ms = 0;
            particle_gen.particles[i].age = 0.0f;
            my_particle_generate_cb(&particle_gen.particles[i]);
            spawned++;
        }
    }
    
    // Trigger LED Flash & Haptic Vibration (Note: Hardware vibration sync is system-handled)
    haptic_vibration_decay = 1.0f;
    blit_vibration = 1.0f;
    rgb_led_fade = blit_pen_init(255, 0, 100, 255);
}

/* --- Persistent Saves & File I/O State (Tab 4) --- */
static uint32_t saved_highscore = 1000;
static char file_log_content[128] = "Press Y to append/read playlog.txt";
static char file_read_buffer[128] = "Press Y to append and read playlog.txt";
static bool save_alert_active = false;
static uint32_t save_alert_time = 0;
static char save_alert_message[64];
static int selected_save_slot = 0;

/**
 * @brief Saves highscore state persistently via standard SDK save wrapper.
 */
static void perform_save(void) {
    bool ok = blit_save_data(&saved_highscore, sizeof(saved_highscore), selected_save_slot);
    snprintf(save_alert_message, sizeof(save_alert_message), ok ? "SAVED SLOT %d" : "SAVE FAILED (SLOT %d)", selected_save_slot);
    save_alert_active = true;
    save_alert_time = blit_now() + 1500;
    play_synth_note(800, 100);
}

/**
 * @brief Loads highscore state persistently via standard SDK load wrapper.
 */
static void perform_load(void) {
    bool ok = blit_load_data(&saved_highscore, sizeof(saved_highscore), selected_save_slot);
    snprintf(save_alert_message, sizeof(save_alert_message), ok ? "LOADED SLOT %d" : "NO VALID SAVE (SLOT %d)", selected_save_slot);
    save_alert_active = true;
    save_alert_time = blit_now() + 1500;
    play_synth_note(600, 100);
}

/**
 * @brief Writes session timestamp logs directly to playlog.txt on the FAT32 SD card.
 */
static void write_session_log(void) {
    // Open file in append mode. Creates file automatically if missing.
    blit_file_t file = blit_file_open("playlog.txt", BLIT_FILE_APPEND | BLIT_FILE_WRITE);
    if (file.fh) {
        char buf[64];
        sprintf(buf, "Play session timestamp: %lu ms\r\n", (unsigned long)blit_now());
        
        // Write data. Append mode forces write to begin at current file size offset.
        int32_t bytes_written = blit_file_write(&file, file.size, strlen(buf), buf);
        blit_file_close(&file);
        
        if (bytes_written > 0) {
            snprintf(file_log_content, sizeof(file_log_content), "Logged: %s", buf);
        } else {
            strcpy(file_log_content, "Write error inside playlog.txt");
        }
    } else {
        strcpy(file_log_content, "Failed to open playlog.txt for writing");
    }
}

/**
 * @brief Reads logs back from playlog.txt on the FAT32 SD card.
 */
static void read_session_log(void) {
    blit_file_t file = blit_file_open("playlog.txt", BLIT_FILE_READ);
    if (file.fh) {
        // Read up to 127 bytes from the beginning of the file (offset 0)
        uint32_t to_read = file.size > 127 ? 127 : file.size;
        int32_t bytes_read = blit_file_read(&file, 0, to_read, file_read_buffer);
        blit_file_close(&file);
        
        if (bytes_read >= 0) {
            file_read_buffer[bytes_read] = '\0';
        } else {
            strcpy(file_read_buffer, "Error reading playlog.txt data");
        }
    } else {
        strcpy(file_read_buffer, "playlog.txt does not exist yet!");
    }
}


/* --- SDK Lifecycle Callbacks --- */

/**
 * @brief  Init callback. Executed once at application bootloader initialization.
 * @param  time System ticks elapsed since startup (ms).
 */
void init(uint32_t time) {
    (void)time;
    LOG_INFO("PLAYGROUND", "Initializing SDK Playground Application...");
    if (!blit_set_save_identity("my32blit_playground"))
        LOG_WARN("PLAYGROUND", "Per-game save capability unavailable");

    // 1. Initialize Screen Mode
    blit_set_screen_mode(current_mode);

    // 2. Load Packed Graphic Assets
    // We parse PNG raw headers and register them into standalone surfaces
    blit_surface_unload(&bg_surface);
    blit_surface_unload(&icon_surface);
    if (!blit_surface_load_sized(&bg_surface, asset_background, asset_background_length) ||
        !blit_surface_load_sized(&icon_surface, asset_icon, asset_icon_length)) {
        blit_debug("Failed to decode playground sprites");
        exit(1);
    }
    
    // Bind main framebuffer sprites pointer to our loaded icon surface
    blit_fb.sprites = &icon_surface;

    // 3. Register and Start Tweens
    // Tween pulse oscillates between 3.0f and 16.0f (used for primitive circles)
    blit_tween_init(&pulse_tween, blit_tween_sine, 3.0f, 16.0f, 1000, -1);
    blit_tween_register(&pulse_tween);
    blit_tween_start(&pulse_tween);

    // Panning banner tween moves horizontal text coordinates
    blit_tween_init(&banner_tween, blit_tween_linear, -120.0f, 200.0f, 4000, -1);
    blit_tween_register(&banner_tween);
    blit_tween_start(&banner_tween);

    // 4. Initialize Particle Generator
    // Allocates active particles array and configures our custom generator callback
    blit_particle_generator_init(&particle_gen, MAX_PARTICLES, 1200, my_particle_generate_cb);
    
    // Set a steady background generation rate (3 particles per second)
    particle_gen.generate_per_ms = 3;
}

/**
 * @brief  Logic tick callback. Called at fixed ~100Hz frequency.
 * @param  time System ticks elapsed since startup (ms).
 * @return Returns exit code (always 0 to keep application looping).
 */
int HOT_CODE update(uint32_t time) {
    (void)time;
    uint32_t update_start = blit_now();

    /* Dynamic Resolution Toggle:
     * Toggles resolution on joystick click, button X on Tab 0, or by holding DPAD Up and pressing MENU.
     * Coordinate mapping handles UI adjustments gracefully on the next render cycle.
     */
    if (blit_buttons_pressed(BLIT_BUTTON_JOYSTICK) || 
        (blit_buttons_pressed(BLIT_BUTTON_X) && current_tab == 0) ||
        (blit_buttons_pressed(BLIT_BUTTON_MENU) && blit_buttons_state(BLIT_BUTTON_DPAD_UP))) {
        current_mode = (current_mode == BLIT_SCREEN_MODE_LORES) ? BLIT_SCREEN_MODE_HIRES : BLIT_SCREEN_MODE_LORES;
        blit_set_screen_mode(current_mode);
        play_synth_note(1000, 60);
    }

    // Toggle Profiler Overlay: Press MENU button by itself (without DPAD Up)
    else if (blit_buttons_pressed(BLIT_BUTTON_MENU)) {
        show_profiler = !show_profiler;
        play_synth_note(500, 40);
    }

    // Navigate Dashboard Tabs: DPAD LEFT / RIGHT
    if (blit_buttons_pressed(BLIT_BUTTON_DPAD_LEFT)) {
        current_tab = (current_tab - 1 + NUM_TABS) % NUM_TABS;
        play_synth_note(523, 50); // Beep note C5
    }
    if (blit_buttons_pressed(BLIT_BUTTON_DPAD_RIGHT)) {
        current_tab = (current_tab + 1) % NUM_TABS;
        play_synth_note(659, 50); // Beep note E5
    }

    // Fading elements & decay updates
    if (haptic_vibration_decay > 0.0f) {
        haptic_vibration_decay -= 0.05f;
        if (haptic_vibration_decay < 0.0f) {
            haptic_vibration_decay = 0.0f;
            blit_vibration = 0.0f;
        } else {
            blit_vibration = haptic_vibration_decay;
        }
    }
    
    // Fade RGB LED over time
    if (rgb_led_fade.r > 0) rgb_led_fade.r = (rgb_led_fade.r >= 8) ? rgb_led_fade.r - 8 : 0;
    if (rgb_led_fade.g > 0) rgb_led_fade.g = (rgb_led_fade.g >= 8) ? rgb_led_fade.g - 8 : 0;
    if (rgb_led_fade.b > 0) rgb_led_fade.b = (rgb_led_fade.b >= 8) ? rgb_led_fade.b - 8 : 0;
    blit_LED = rgb_led_fade;

    // --- Tab-Specific Logic updates ---

    if (current_tab == 0) {
        // Star geometry rotation speed
        rot_angle += 0.03f;
        if (rot_angle >= 2.0f * 3.14159f) {
            rot_angle = 0.0f;
        }
    }
    else if (current_tab == 1) {
        // Change Waveforms: DPAD UP / DOWN
        if (blit_buttons_pressed(BLIT_BUTTON_DPAD_UP)) {
            waveform_index = (waveform_index - 1 + 5) % 5;
            play_synth_note(440, 80);
        }
        if (blit_buttons_pressed(BLIT_BUTTON_DPAD_DOWN)) {
            waveform_index = (waveform_index + 1) % 5;
            play_synth_note(440, 80);
        }

        // Map waveforms
        switch (waveform_index) {
            case 0: active_waveform = BLIT_WAVEFORM_SQUARE; break;
            case 1: active_waveform = BLIT_WAVEFORM_SINE; break;
            case 2: active_waveform = BLIT_WAVEFORM_SAW; break;
            case 3: active_waveform = BLIT_WAVEFORM_TRIANGLE; break;
            case 4: active_waveform = BLIT_WAVEFORM_NOISE; break;
        }

        // Joystick bend adjustments (Pitch and Release)
        // Standalone joystick is forced to 0.0f, but we keep the logic ready
        active_frequency = 440 + (uint32_t)(blit_input.joystick.y * 220.0f);
        adsr_release_ms = 200 + (uint32_t)(blit_input.joystick.x * 150.0f);

        // Sound keys triggers
        if (blit_buttons_pressed(BLIT_BUTTON_A)) play_synth_note(262, adsr_release_ms); // C4
        if (blit_buttons_pressed(BLIT_BUTTON_B)) play_synth_note(294, adsr_release_ms); // D4
        if (blit_buttons_pressed(BLIT_BUTTON_X)) play_synth_note(330, adsr_release_ms); // E4
        if (blit_buttons_pressed(BLIT_BUTTON_Y)) play_synth_note(349, adsr_release_ms); // F4
        
        // Osc phase updates
        synth_phase += 0.15f;
    }
    else if (current_tab == 2) {
        // Dynamically map Accelerometer tilt axes (x, y) to gravity vector forces
        // Tilt data controls particle vector flow
        particle_gen.force.x = blit_input.tilt.x * 120.0f;
        particle_gen.force.y = -blit_input.tilt.y * 120.0f; // Invert physics coordinates

        // Spawn a burst of neon sparks on any Action Button click
        if (blit_buttons_pressed(BLIT_BUTTON_A | BLIT_BUTTON_B | BLIT_BUTTON_X | BLIT_BUTTON_Y)) {
            spawn_particle_burst();
        }

        // Tick-update the active SDK particle array
        blit_particle_generator_update(&particle_gen, 10);
    }
    else if (current_tab == 3) {
        if (blit_buttons_pressed(BLIT_BUTTON_X)) blit_backlight = blit_backlight < 1.0f ? 1.0f : 0.5f;
    }
    else if (current_tab == 4) {
        // Persistent Slot Modification (Saves API)
        if (blit_buttons_pressed(BLIT_BUTTON_DPAD_UP)) {
            saved_highscore += 100;
        }
        if (blit_buttons_pressed(BLIT_BUTTON_DPAD_DOWN)) {
            if (saved_highscore >= 100) saved_highscore -= 100;
        }
        
        // Save (B) & Load (A) triggers
        if (blit_buttons_pressed(BLIT_BUTTON_B)) {
            perform_save();
        }
        if (blit_buttons_pressed(BLIT_BUTTON_A)) {
            perform_load();
        }

        if (blit_buttons_pressed(BLIT_BUTTON_X)) selected_save_slot = 1 - selected_save_slot;
        if (blit_buttons_pressed(BLIT_BUTTON_Y)) {
            write_session_log();
            read_session_log();
        }
    }

    if (current_tab == 5) update_diagnostics(blit_now());

    logic_duration = blit_now() - update_start;
    return 0;
}

/* --- Render Helper Functions --- */

/**
 * @brief Draws a stylized header bar displaying system health, FPS, and status.
 */
static void render_header_bar(void) {
    // Top background panel
    blit_fb.pen = blit_pen_init(12, 28, 54, 255);
    blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 0, blit_fb.bounds.w, sc_y(14)));

    // Active Tab Name Display
    const char *tab_titles[] = {
        "1. VECTOR DRAWING",
        "2. AUDIO & SYNTH",
        "3. PHYSICS SPARKS",
        "4. INPUT METERS",
        "5. FILE SYSTEM / SAVES",
        "6. MEMORY / AUDIO"
    };

    blit_fb.pen = blit_pen_init(0, 200, 255, 255);
    blit_surface_text(&blit_fb, tab_titles[current_tab], &blit_minimal_font, blit_point_init(sc_x(4), sc_y(3)), true, BLIT_ALIGN_LEFT);

    // Dynamic resolution label
    char mode_str[16];
    sprintf(mode_str, "%s", (current_mode == BLIT_SCREEN_MODE_LORES) ? "LORES" : "HIRES");
    blit_fb.pen = blit_pen_init(255, 215, 0, 255);
    blit_surface_text(&blit_fb, mode_str, &blit_minimal_font, blit_point_init(blit_fb.bounds.w - sc_x(4), sc_y(3)), true, BLIT_ALIGN_RIGHT);
}

/**
 * @brief Draws a slide-selector dot array at the bottom of the display.
 */
static void render_footer_bar(void) {
    // Bottom panel back
    blit_fb.pen = blit_pen_init(10, 15, 30, 255);
    blit_surface_fill_rect(&blit_fb, blit_rect_init(0, blit_fb.bounds.h - sc_y(10), blit_fb.bounds.w, sc_y(10)));

    // Indicators layout
    for (int i = 0; i < NUM_TABS; i++) {
        if (i == current_tab) {
            blit_fb.pen = blit_pen_init(0, 255, 200, 255); // Highlight
        } else {
            blit_fb.pen = blit_pen_init(45, 60, 85, 255);
        }
        
        // Draw small horizontal capsule dots
        blit_surface_fill_rect(&blit_fb, blit_rect_init(
            (blit_fb.bounds.w / 2) - (NUM_TABS * 8) + (i * 16),
            blit_fb.bounds.h - sc_y(7),
            sc_x(10),
            sc_y(4)
        ));
    }
}

/**
 * @brief Helper to render flat telemetry variables inside slider progress bars.
 */
static void draw_telemetry_bar(int y, const char *label, float val, float min_val, float max_val, blit_pen_t bar_color) {
    // Render text label
    char label_str[32];
    sprintf(label_str, "%s: %.2f", label, (double)val);
    blit_fb.pen = blit_pen_init(220, 220, 220, 255);
    blit_surface_text(&blit_fb, label_str, &blit_minimal_font, blit_point_init(sc_x(10), sc_y(y)), true, BLIT_ALIGN_LEFT);

    // Draw bar background track
    blit_fb.pen = blit_pen_init(30, 35, 50, 255);
    blit_rect_t bar_bg = blit_rect_init(sc_x(80), sc_y(y + 2), sc_x(70), sc_y(4));
    blit_surface_fill_rect(&blit_fb, bar_bg);

    // Calculate filled width ratio
    float range = max_val - min_val;
    if (range <= 0.0f) range = 1.0f;
    float normalized = (val - min_val) / range;
    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;

    int fill_w = (int)(normalized * (float)sc_x(70));
    
    // Draw filled portion
    blit_fb.pen = bar_color;
    blit_rect_t bar_fill = blit_rect_init(sc_x(80), sc_y(y + 2), fill_w, sc_y(4));
    blit_surface_fill_rect(&blit_fb, bar_fill);
}

/**
 * @brief  Graphics rendering callback. Called at display refresh frequency.
 * @param  time System ticks elapsed since startup (ms).
 */
void render(uint32_t time) {
    (void)time;
    uint32_t render_start = blit_now();
    if (have_previous_render) {
        frame_interval_ms = render_start - previous_render_ms;
        if (frame_interval_ms > peak_frame_interval_ms) peak_frame_interval_ms = frame_interval_ms;
    }
    previous_render_ms = render_start;
    have_previous_render = true;

    // 1. Draw dynamic background grid
    blit_fb.pen = blit_pen_init(8, 12, 22, 255); // Rich midnight navy
    blit_surface_clear(&blit_fb);

    // Draw grid lines to visually demonstrate pixel alignment in lores/hires
    blit_fb.pen = blit_pen_init(16, 22, 36, 255);
    for (int x = 0; x < blit_fb.bounds.w; x += sc_x(16)) {
        blit_surface_line(&blit_fb, blit_point_init(x, 0), blit_point_init(x, blit_fb.bounds.h));
    }
    for (int y = 0; y < blit_fb.bounds.h; y += sc_y(16)) {
        blit_surface_line(&blit_fb, blit_point_init(0, y), blit_point_init(blit_fb.bounds.w, y));
    }

    // 2. Render Header & Navigation
    render_header_bar();
    render_footer_bar();

    // 3. Render Tab Contents
    switch (current_tab) {
        
        case 0: { /* --- Tab 0: Primitives & Rendering Pipeline --- */
            
            // Breathe circle using the Sine tween value
            int breath_r = (int)pulse_tween.value;
            blit_fb.pen = blit_pen_init(255, 30, 120, 200); // Semi-transparent magenta
            blit_surface_circle(&blit_fb, blit_point_init(sc_x(30), sc_y(50)), breath_r);
            
            // Rotating star geometry (fan triangulation)
            blit_point_t star_verts[5];
            for (int i = 0; i < 5; i++) {
                float angle = rot_angle + ((float)i * 2.0f * 3.14159f / 5.0f);
                float r = (i % 2 == 0) ? sc_x(16) : sc_x(7);
                star_verts[i] = blit_point_init(
                    sc_x(115) + (int)(cosf(angle) * r),
                    sc_y(50) + (int)(sinf(angle) * r)
                );
            }
            
            blit_fb.pen = blit_pen_init(0, 255, 127, 255); // Emerald green
            blit_surface_triangle(&blit_fb, star_verts[0], star_verts[2], star_verts[4]);
            blit_fb.pen = blit_pen_init(0, 200, 100, 255);
            blit_surface_triangle(&blit_fb, star_verts[1], star_verts[3], star_verts[0]);

            // Draw line connecting geometries
            blit_fb.pen = blit_pen_init(80, 100, 140, 255);
            blit_surface_line(&blit_fb, blit_point_init(sc_x(30), sc_y(50)), blit_point_init(sc_x(115), sc_y(50)));

            // Text font comparisons
            blit_fb.pen = blit_pen_init(255, 255, 255, 255);
            blit_surface_text(&blit_fb, "FAT FONT", &blit_fat_font, blit_point_init(sc_x(10), sc_y(80)), true, BLIT_ALIGN_LEFT);
            blit_fb.pen = blit_pen_init(180, 220, 255, 255);
            blit_surface_text(&blit_fb, "OUTLINE TEXT", &blit_outline_font, blit_point_init(sc_x(80), sc_y(80)), true, BLIT_ALIGN_CENTER_H);
            blit_fb.pen = blit_pen_init(255, 255, 150, 255);
            blit_surface_text(&blit_fb, "MINIMAL", &blit_minimal_font, blit_point_init(blit_fb.bounds.w - sc_x(10), sc_y(80)), true, BLIT_ALIGN_RIGHT);

            // Stretched asset drawing (Draw game logo sprite)
            // asset_icon contains the game's icon. We render it rotated/scaled.
            blit_rect_t src_r = blit_rect_init(0, 0, 16, 16);
            blit_rect_t dst_r = blit_rect_init(sc_x(72), sc_y(38), sc_x(16), sc_y(16));
            blit_surface_stretch_blit(&blit_fb, &icon_surface, src_r, dst_r, BLIT_TRANSFORM_NONE);

            // Banner Easing scrolling display
            int banner_x = (int)banner_tween.value;
            blit_fb.pen = blit_pen_init(255, 165, 0, 255); // Orange
            blit_surface_text(&blit_fb, "PRESS X OR JOYSTICK TO TOGGLE RESOLUTION MODE", &blit_minimal_font, blit_point_init(banner_x, sc_y(102)), true, BLIT_ALIGN_LEFT);
            break;

        }

        case 1: { /* --- Tab 1: Interactive Audio Synthesizer --- */
            
            blit_fb.pen = blit_pen_init(255, 255, 255, 255);
            blit_surface_text(&blit_fb, "8-CHANNEL ADSR MIXER", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(20)), true, BLIT_ALIGN_LEFT);

            // Active Waveform Indicator
            blit_fb.pen = blit_pen_init(255, 255, 0, 255);
            char wav_str[32];
            sprintf(wav_str, "WAVE: %s", waveform_names[waveform_index]);
            blit_surface_text(&blit_fb, wav_str, &blit_minimal_font, blit_point_init(sc_x(10), sc_y(32)), true, BLIT_ALIGN_LEFT);
            
            blit_fb.pen = blit_pen_init(120, 140, 160, 255);
            blit_surface_text(&blit_fb, "(DPAD Up/Down to switch)", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(42)), true, BLIT_ALIGN_LEFT);

            // Controls instructions
            blit_fb.pen = blit_pen_init(0, 200, 255, 255);
            blit_surface_text(&blit_fb, "[A] Play C4   [B] Play D4", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(58)), true, BLIT_ALIGN_LEFT);
            blit_surface_text(&blit_fb, "[X] Play E4   [Y] Play F4", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(68)), true, BLIT_ALIGN_LEFT);

            // Oscilloscope Simulated Waveform
            // Renders real-time waveform movements based on active waveform selection
            blit_fb.pen = blit_pen_init(10, 30, 45, 255);
            blit_rect_t scope_rect = blit_rect_init(sc_x(10), sc_y(82), sc_x(140), sc_y(22));
            blit_surface_fill_rect(&blit_fb, scope_rect);

            blit_fb.pen = blit_pen_init(0, 255, 150, 255); // Neon green osc line
            int prev_y = -1;
            for (int x = 0; x < sc_x(140); x++) {
                float theta = (float)x * 0.15f - synth_phase;
                float sample = 0.0f;

                switch (waveform_index) {
                    case 0: // SQUARE
                        sample = sinf(theta) >= 0.0f ? 1.0f : -1.0f;
                        break;
                    case 1: // SINE
                        sample = sinf(theta);
                        break;
                    case 2: // SAW
                        sample = fmodf(theta, 2.0f * 3.14159f) / 3.14159f - 1.0f;
                        break;
                    case 3: // TRIANGLE
                        sample = fabsf(fmodf(theta, 4.0f) - 2.0f) - 1.0f;
                        break;
                    case 4: // NOISE
                        sample = ((float)(blit_random() % 100) / 50.0f) - 1.0f;
                        break;
                }

                int draw_x = sc_x(10) + x;
                int draw_y = sc_y(93) + (int)(sample * (float)sc_y(8));

                if (prev_y != -1) {
                    blit_surface_line(&blit_fb, blit_point_init(draw_x - 1, prev_y), blit_point_init(draw_x, draw_y));
                }
                prev_y = draw_y;
            }
            break;
        }

        case 2: { /* --- Tab 2: Particle Physics & Tilt Gravity --- */
            
            blit_fb.pen = blit_pen_init(255, 255, 255, 255);
            blit_surface_text(&blit_fb, "PHYSICS PARTICLES GRID", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(20)), true, BLIT_ALIGN_LEFT);

            // Instructions
            blit_fb.pen = blit_pen_init(200, 200, 200, 255);
            blit_surface_text(&blit_fb, "Tilt console to shift gravity", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(32)), true, BLIT_ALIGN_LEFT);
            blit_surface_text(&blit_fb, "Press A/B/X/Y for explosions!", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(42)), true, BLIT_ALIGN_LEFT);

            // Visualize Gravity Vector Direction
            int grav_x = sc_x(80) + (int)(blit_input.tilt.x * (float)sc_x(15));
            int grav_y = sc_y(68) - (int)(blit_input.tilt.y * (float)sc_y(15));
            
            blit_fb.pen = blit_pen_init(50, 50, 50, 255);
            blit_surface_circle(&blit_fb, blit_point_init(sc_x(80), sc_y(68)), sc_x(15));
            blit_fb.pen = blit_pen_init(255, 215, 0, 255); // Golden center dot
            blit_surface_circle(&blit_fb, blit_point_init(sc_x(80), sc_y(68)), sc_x(2));
            blit_fb.pen = blit_pen_init(0, 255, 255, 255); // Cyan gravity vector line
            blit_surface_line(&blit_fb, blit_point_init(sc_x(80), sc_y(68)), blit_point_init(grav_x, grav_y));

            // Render active sparks particles
            for (uint32_t i = 0; i < particle_gen.max_particles; i++) {
                if (particle_gen.particles[i].active) {
                    blit_particle_t *p = &particle_gen.particles[i];
                    blit_point_t pt = blit_point_from_vec2(p->pos);

                    // Re-position particles bounds safely inside viewport
                    if (pt.x < 0) { p->pos.x = (float)blit_fb.bounds.w; pt.x = (int)p->pos.x; }
                    if (pt.x > blit_fb.bounds.w) { p->pos.x = 0.0f; pt.x = 0; }
                    if (pt.y < sc_y(14)) { p->pos.y = (float)(blit_fb.bounds.h - sc_y(10)); pt.y = (int)p->pos.y; p->vel.y *= -0.3f; }
                    if (pt.y > blit_fb.bounds.h - sc_y(10)) { p->pos.y = (float)sc_y(14); pt.y = (int)p->pos.y; p->vel.y *= -0.3f; }

                    // Dynamic particle fading color based on age
                    uint8_t alpha = (uint8_t)((1.0f - p->age) * 255.0f);
                    blit_fb.pen = blit_pen_init(255, (uint8_t)(p->age * 200.0f), 50, alpha);
                    blit_surface_pixel(&blit_fb, pt);
                }
            }
            break;
        }

        case 3: { /* --- Tab 3: Sensors & Input Telemetry --- */
            
            // Plot Accelerometer axes
            draw_telemetry_bar(20, "ACCEL X", blit_input.tilt.x, -1.0f, 1.0f, blit_pen_init(255, 100, 0, 255));
            draw_telemetry_bar(30, "ACCEL Y", blit_input.tilt.y, -1.0f, 1.0f, blit_pen_init(0, 255, 100, 255));
            draw_telemetry_bar(40, "ACCEL Z", blit_input.tilt.z, -1.0f, 1.0f, blit_pen_init(0, 150, 255, 255));

            // Monitor button flags state
            blit_fb.pen = blit_pen_init(200, 200, 200, 255);
            blit_surface_text(&blit_fb, "PRESSED BUTTONS:", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(55)), true, BLIT_ALIGN_LEFT);

            char btn_buf[64] = "";
            if (blit_buttons_state(BLIT_BUTTON_A)) strcat(btn_buf, "A ");
            if (blit_buttons_state(BLIT_BUTTON_B)) strcat(btn_buf, "B ");
            if (blit_buttons_state(BLIT_BUTTON_X)) strcat(btn_buf, "X ");
            if (blit_buttons_state(BLIT_BUTTON_Y)) strcat(btn_buf, "Y ");
            if (blit_buttons_state(BLIT_BUTTON_DPAD_UP)) strcat(btn_buf, "UP ");
            if (blit_buttons_state(BLIT_BUTTON_DPAD_DOWN)) strcat(btn_buf, "DOWN ");
            if (blit_buttons_state(BLIT_BUTTON_MENU)) strcat(btn_buf, "MENU ");
            if (blit_buttons_state(BLIT_BUTTON_JOYSTICK)) strcat(btn_buf, "JOYCLK ");

            if (strlen(btn_buf) == 0) strcpy(btn_buf, "NONE");

            blit_fb.pen = blit_pen_init(255, 255, 0, 255);
            blit_surface_text(&blit_fb, btn_buf, &blit_minimal_font, blit_point_init(sc_x(10), sc_y(65)), true, BLIT_ALIGN_LEFT);

            // Vibration/LED details with bridge sync explanation
            blit_fb.pen = blit_pen_init(120, 140, 160, 255);
            char haptic_str[64];
            sprintf(haptic_str, "LED: R=%d G=%d B=%d (Device output)", blit_LED.r, blit_LED.g, blit_LED.b);
            blit_surface_text(&blit_fb, haptic_str, &blit_minimal_font, blit_point_init(sc_x(10), sc_y(78)), true, BLIT_ALIGN_LEFT);

            sprintf(haptic_str, "Haptics Vibe: %.2f (Device output)", (double)blit_vibration);
            blit_surface_text(&blit_fb, haptic_str, &blit_minimal_font, blit_point_init(sc_x(10), sc_y(88)), true, BLIT_ALIGN_LEFT);
            blit_surface_text(&blit_fb, "[X] Toggle backlight", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(100)), true, BLIT_ALIGN_LEFT);
            break;
        }

        case 4: { /* --- Tab 4: Saved Data & File I/O --- */
            
            blit_fb.pen = blit_pen_init(255, 255, 255, 255);
            blit_surface_text(&blit_fb, "PERSISTENT SAVES & SD FILE I/O", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(20)), true, BLIT_ALIGN_LEFT);

            // Persistent variable slot demo
            char score_str[48];
            snprintf(score_str, sizeof(score_str), "Slot %d value: %lu", selected_save_slot, (unsigned long)saved_highscore);
            blit_fb.pen = blit_pen_init(0, 255, 200, 255);
            blit_surface_text(&blit_fb, score_str, &blit_minimal_font, blit_point_init(sc_x(10), sc_y(32)), true, BLIT_ALIGN_LEFT);

            blit_fb.pen = blit_pen_init(150, 170, 190, 255);
            blit_surface_text(&blit_fb, "DPAD Up/Dn: change  (B): Save  (A): Load", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(42)), true, BLIT_ALIGN_LEFT);

            // File operations directions
            blit_fb.pen = blit_pen_init(0, 190, 255, 255);
            blit_surface_text(&blit_fb, "[X] Switch save slot 0 / 1", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(56)), true, BLIT_ALIGN_LEFT);
            blit_surface_text(&blit_fb, "[Y] Append log and read back", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(66)), true, BLIT_ALIGN_LEFT);

            // Live contents read from log
            blit_fb.pen = blit_pen_init(120, 130, 140, 255);
            blit_surface_text(&blit_fb, "LOG WRITE STATUS:", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(80)), true, BLIT_ALIGN_LEFT);
            blit_fb.pen = blit_pen_init(220, 220, 220, 255);
            blit_surface_text(&blit_fb, file_log_content, &blit_minimal_font, blit_point_init(sc_x(10), sc_y(88)), true, BLIT_ALIGN_LEFT);

            blit_fb.pen = blit_pen_init(120, 130, 140, 255);
            blit_surface_text(&blit_fb, "READ FILE VALUE:", &blit_minimal_font, blit_point_init(sc_x(10), sc_y(97)), true, BLIT_ALIGN_LEFT);
            blit_fb.pen = blit_pen_init(255, 200, 50, 255);
            blit_surface_text(&blit_fb, file_read_buffer, &blit_minimal_font, blit_point_init(sc_x(10), sc_y(105)), true, BLIT_ALIGN_LEFT);
            break;
        }
        case 5: render_diagnostics(); break;
    }

    // 4. Save/Load Overlay notification
    if (save_alert_active) {
        if (blit_now() < save_alert_time) {
            blit_fb.pen = blit_pen_init(0, 0, 0, 220); // Dark backdrop box
            blit_rect_t notice_bg = blit_rect_init(sc_x(15), sc_y(45), sc_x(130), sc_y(30));
            blit_surface_fill_rect(&blit_fb, notice_bg);

            // Border outline
            blit_fb.pen = blit_pen_init(0, 255, 200, 255);
            blit_surface_line(&blit_fb, blit_point_init(sc_x(15), sc_y(45)), blit_point_init(sc_x(145), sc_y(45)));
            blit_surface_line(&blit_fb, blit_point_init(sc_x(15), sc_y(75)), blit_point_init(sc_x(145), sc_y(75)));
            blit_surface_line(&blit_fb, blit_point_init(sc_x(15), sc_y(45)), blit_point_init(sc_x(15), sc_y(75)));
            blit_surface_line(&blit_fb, blit_point_init(sc_x(145), sc_y(45)), blit_point_init(sc_x(145), sc_y(75)));

            blit_fb.pen = blit_pen_init(255, 255, 255, 255);
            blit_surface_text(&blit_fb, save_alert_message, &blit_minimal_font, blit_point_init(sc_x(80), sc_y(56)), true, BLIT_ALIGN_CENTER_H);
        } else {
            save_alert_active = false;
        }
    }

    // 5. Render Custom Profiler Overlay (if toggled)
    if (show_profiler) {
        // Semi-transparent background box
        blit_fb.pen = blit_pen_init(0, 0, 0, 180);
        blit_rect_t box = blit_rect_init(blit_fb.bounds.w - sc_x(100), sc_y(20), sc_x(95), sc_y(45));
        blit_surface_fill_rect(&blit_fb, box);

        // Border outline
        blit_fb.pen = blit_pen_init(0, 200, 255, 255);
        blit_surface_line(&blit_fb, blit_point_init(box.x, box.y), blit_point_init(box.x + box.w, box.y));
        blit_surface_line(&blit_fb, blit_point_init(box.x, box.y + box.h), blit_point_init(box.x + box.w, box.y + box.h));
        blit_surface_line(&blit_fb, blit_point_init(box.x, box.y), blit_point_init(box.x, box.y + box.h));
        blit_surface_line(&blit_fb, blit_point_init(box.x + box.w, box.y), blit_point_init(box.x + box.w, box.y + box.h));

        // Text metrics
        char buf[32];
        blit_fb.pen = blit_pen_init(255, 255, 255, 255);
        
        sprintf(buf, "FPS: %lu", (unsigned long)current_fps);
        blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(box.x + sc_x(5), box.y + sc_y(4)), true, BLIT_ALIGN_LEFT);

        sprintf(buf, "LOG: %lu ms", (unsigned long)logic_duration);
        blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(box.x + sc_x(5), box.y + sc_y(14)), true, BLIT_ALIGN_LEFT);

        sprintf(buf, "REN: %lu ms", (unsigned long)render_duration);
        blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(box.x + sc_x(5), box.y + sc_y(24)), true, BLIT_ALIGN_LEFT);

        // Visual Load Bar
        blit_fb.pen = blit_pen_init(60, 60, 60, 255);
        blit_surface_fill_rect(&blit_fb, blit_rect_init(box.x + sc_x(5), box.y + sc_y(36), sc_x(85), sc_y(3)));

        uint32_t total_time = logic_duration + render_duration;
        float load = (float)total_time / 10.0f; // Target 10ms for 100fps
        if (load > 1.0f) load = 1.0f;
        int bar_w = (int)(load * (float)sc_x(85));

        blit_fb.pen = (load > 0.85f) ? blit_pen_init(255, 50, 50, 255) : blit_pen_init(0, 255, 127, 255);
        blit_surface_fill_rect(&blit_fb, blit_rect_init(box.x + sc_x(5), box.y + sc_y(36), bar_w, sc_y(3)));
    }

    // Update FPS calculation
    frame_count++;
    uint32_t current_time = blit_now();
    if (current_time - last_fps_update >= 1000) {
        current_fps = frame_count;
        frame_count = 0;
        last_fps_update = current_time;
    }
    
    render_duration = blit_now() - render_start;
}
