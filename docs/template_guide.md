# My32Blit_C Boilerplate Template Guide

This guide describes the structure of the boilerplate repository, how to navigate its systems playground, and how to adapt it to create your own C-API games.

---

## 1. Boilerplate Structure

The template is designed as a standalone project referencing the `My32Blit_C` SDK. It contains:

* **`game.c`**: The main application file containing the lifecycle entry points (`init`, `update`, `render`) and the multi-tab interactive dashboard demo.
* **`syscalls.c`**: Standard stub functions required by GCC Newlib for bare-metal embedded builds (e.g. `_sbrk` heap allocation wrapper).
* **`app.ld`**: Memory layout descriptor mapping executable regions.
* **`assets.yml`**: Asset compiler config. Packaged with a default background page and game controller icon.
* **`metadata.yml`**: Application properties (title, author, categories, description, icon) parsed by the firmware launcher.

---

## 2. Navigating the Playground Controls

The boilerplate project includes a 5-tab systems inspector to demonstrate all SDK modules:

| Tab Index | Tab Title | DPAD Controls | Action Buttons | Joystick / Tilt |
| :--- | :--- | :--- | :--- | :--- |
| **Tab 0** | Vector Drawing | — | **X**: Toggle HIRES / LORES | **JOYCLK**: Toggle resolution |
| **Tab 1** | Audio Synth | **Up / Down**: Waveform | **A/B/X/Y**: C4/D4/E4/F4 keys | **Joystick**: Pitch / ADSR decay |
| **Tab 2** | Physics Sparks | — | **A/B/X/Y**: Detonate sparks | **Tilt**: Shifts gravity direction |
| **Tab 3** | Input Meters | — | — | **Buttons/Tilt**: Gauge monitors |
| **Tab 4** | Saves & File I/O | **Up / Down**: Adjust value | **A**: Load / **B**: Save slot<br>**X**: Write log / **Y**: Read log | — |

* **Global Navigation**: Press **DPAD Left** or **DPAD Right** to switch tabs. Press **MENU** by itself to show/hide the performance profiler gauge.

---

## 3. Customizing the Boilerplate for Your Game

To turn this template into your own custom game or app:

### Step 1: Clean Up the Code
Open `game.c` and remove the tabs switcher code:
1. Delete the tab rendering sections (`switch (current_tab)`) inside `render()`.
2. Delete the tab update logic (`if (current_tab == ...)`) inside `update()`.
3. Keep the core structures: `blit_set_screen_mode()` call in `init()`, and basic background drawing in `render()`.

### Step 2: Configure Game Properties
Open `metadata.yml` and personalize the game headers:
```yaml
title: My Retro Game
description: A custom 32blit action game.
author: Your Name
version: 1.0.0
```

### Step 3: Set Up Your Assets
Place your sprites, tilemaps, or raw sound files inside the `assets/` folder, register them in `assets.yml`, and build the project to auto-generate the C structures in `assets.h`.

---

## 4. Reading Inputs in Your Code

The SDK updates inputs once per logic frame. You can inspect inputs using:

* **Button Press Transitions**: `blit_buttons_pressed(BLIT_BUTTON_A)` checks if button A was newly pressed this frame (ideal for jumps, menu select, firing).
* **Button Held States**: `blit_buttons_state(BLIT_BUTTON_DPAD_UP)` checks if the button is currently held down (ideal for continuous movement).
* **Analog Joystick Reading**:
  * `blit_input.joystick.x` and `blit_input.joystick.y` return values between `-1.0f` and `1.0f`.
  * *Note: When the `Joy/DPAD Link` setting is enabled in the system menu, joystick tilts also emulate DPAD button presses.*
