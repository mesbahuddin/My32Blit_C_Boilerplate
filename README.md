# My32Blit_C Boilerplate - SDK Playground Template

This is a comprehensive, interactive **SDK Playground** template designed to demonstrate almost all features of the **32Blit C SDK**. It serves as both an educational playground and a reference codebase for building new games and applications.

See [baseline verification](docs/verification.md) for the coordinated regression
and fresh-build command. The hardening audit findings remain pending; a
successful baseline build is not a runtime correctness guarantee.

---

## 🎮 Playground Features & Tabs

Navigate between the tabs using **DPAD Left** and **DPAD Right**. 

Toggle between **LORES (160x120)** and **HIRES (320x240)** screen resolutions dynamically by pressing **Button X (on Tab 0)**, the **Analog Joystick Click (JOYCLK)**, or by holding **DPAD Up and pressing MENU**. 

Show or hide performance stats by pressing the **MENU** button by itself.

For a detailed walkthrough on adapting this project for your own game, see the **[Template Developer Reference Guide](file:///h:/ProgrammingWorkspaces/Programming_32Blit/32Blit_Workspace_C/My32Blit_C_Boilerplate/docs/template_guide.md)**.

### Tab 0: Primitives & Rendering Pipeline
- **Vector Graphics**: Displays lines, filled circles, rectangles, triangles, and pixels.
- **Real-time Math**: Rotates a custom vector star geometry in real-time using trigonometric calculations (`cosf`/`sinf`).
- **Font Showcase**: Renders text using the SDK's built-in fonts (`outline_font`, `fat_font`, and `minimal_font`) with left, center, and right alignments.
- **Sprite transformations**: Loads and blits the game's icon (`asset_icon`) with rotation and stretching.
- **Controls**:
  - **X**: Toggle HIRES / LORES resolution.


### Tab 1: Interactive Audio Synthesizer
- **Interactive Keyboard**: Plays notes (C4, D4, E4, F4) when you click the action buttons (**A, B, X, Y**).
- **Waveform Selector**: Switch between oscillators (**SQUARE, SINE, SAW, TRIANGLE, NOISE**) using **DPAD Up** and **DPAD Down**.
- **Real-Time Oscilloscope**: Animates a live-moving wave graph showing the active frequency and oscillator shape.
- **Pitch and Decay Bend**: Modulate pitch and ADSR release decay dynamically using the joystick.
- **Controls**:
  - **DPAD Up / Down**: Cycle waveforms.
  - **A / B / X / Y**: Play synthesizer notes (C4, D4, E4, F4).
  - **Joystick**: Modulates ADSR decay and pitch frequency.

### Tab 2: Particle Physics & Tilt Gravity
- **Built-in Particle Generator**: Utilizes the SDK's native `blit_particle_generator_t` API.
- **Tilt Sensor Gravitational Flow**: Shifts the particle gravity vector dynamically in response to the physical console tilt (LIS3DH 3-axis accelerometer).
- **Explosions & Haptics**: Press **A, B, X, or Y** to detonate a burst of neon sparks, flashing the RGB LED and activating haptic rumble.
- **Controls**:
  - **Physical Console Tilt**: Shifts particle gravity.
  - **A / B / X / Y**: Detonate particle explosions, flashes the LED, and triggers haptics.

### Tab 3: Sensors & Telemetry Dashboard
- **Accelerometer Meters**: Live 3-axis accelerometer sensor coordinate graphs.
- **Button Inspector**: Real-time mask status indicating held down buttons.
- **Hardware Sync Info**: Displays LED colors and explains standalone bridge sync bounds.
- **Controls**:
  - **Press buttons / tilt console**: Telemetry gauges will update dynamically.

### Tab 4: Saved Data & File I/O
- **Slot Save/Load (Saves API)**: Modify a highscore value using **DPAD Up / Down**, persistently write it to Slot 0 using **B**, and load it back using **A**.
- **SD Card File I/O**: Open, append, and read text files (`playlog.txt`) directly on the FAT32 partition using **X** and **Y** inputs.
- **Controls**:
  - **DPAD Up / Down**: Increase/decrease highscore values.
  - **B**: Save highscore to Slot 0.
  - **A**: Load highscore from Slot 0.
  - **X**: Append runtime session timestamp to `playlog.txt`.
  - **Y**: Read and print contents from `playlog.txt`.

---

## 🛠️ How to Compile

To compile the playground project into a `.blit` game package:

### 1. Configure the Build System

Configure the CMake build in the `build/` directory using the GCC ARM Toolchain:

```powershell
mkdir build
cd build
cmake .. -GNinja -DCMAKE_TOOLCHAIN_FILE="../../My32Blit_C/cmake/toolchains/gcc-arm-none-eabi.cmake"
```

### 2. Compile the Target

Compile the application using Ninja:

```powershell
ninja
```

This generates:
* **`my_game.blit`**: The finished game payload packed with executable code, relocation lists, category tags, and icons. Copy this file onto your console's SD card under the `/games` directory to run it!
