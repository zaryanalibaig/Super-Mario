# Super Mario Engine (x86 Assembly – NASM + DOSBox)

A 16-bit Real Mode side-scrolling platform game written purely in x86 Assembly language for **EL2003 – Computer Organization and Assembly Language (Fall 2026)** at **National University of Computer & Emerging Sciences (Chiniot-Faisalabad Campus)**.

- **Section:** BAI-3A (AI 3rd Semester)
- **Lab Instructor:** Hassan Sami
- **Target Executable:** `MARIO.COM` (single-segment DOS `.COM`, `ORG 100h`, VGA Mode 13h)
- **Repository:** https://github.com/zaryanalibaig/Super-Mario

---

## Team Members & Module Distribution

| Name | Roll Number | Modules Developed |
|---|---|---|
| **Zaryan Ali Baig** | `25F-0065` | Module 1 (Skeleton & build setup), Module 7 (INT 09h keyboard handler), Module 9 (8.8 fixed-point physics), Module 10 (Collision detection), Module 11 (Enemies & Koopa shell AI), Module 12 (Blocks, coins & mushroom), Module 13 (32-bit score, HUD & bitmap font), Module 14 (State machine & screens), Module 15 (Win/lose, restart & clean exit) |
| **Ali Abdullah** | `25F-0055` | Module 2 (Video mode, `putpixel`, `fill_rect`), Module 3 (60×12 level map, `getTile`, `Validate_map`, `reset_map`), Module 4 (Original sprites, palette & `drawsprite`), Module 5 (Off-screen frame buffer, `REP STOSW`/`MOVSW`), Module 6 (Scrolling camera & `blit_tile16`), Module 8 (INT 08h 30 Hz timer, BIOS chaining & game clock) |

---

## Build and Run Instructions

### Option 1: Using Helper Batch Scripts (Windows)
1. **Assemble:** Run `build.bat` (uses NASM from `PATH`, standard winget path `%LOCALAPPDATA%\bin\NASM\nasm.exe`, or bundled `build\nasm.exe`) to generate `MARIO.COM` in the project root.
2. **Run:** Run `run.bat` to launch `MARIO.COM` in **DOSBox 0.74-3**.
3. **Debug:** Run `debug.bat` to open `src\MARIO.COM` in `AFD.EXE` inside DOSBox.

### Option 2: Manual Commands Inside DOSBox 0.74-3
```bat
mount c C:\path\to\Super-Mario\src
c:
nasm mario.asm -f bin -o MARIO.COM
MARIO.COM
```
To debug with AFD:
```bat
AFD MARIO.COM
```

---

## Controls

| Key | Scan Code | Action |
|---|---|---|
| **Left Arrow** | `4Bh` | Move left |
| **Right Arrow** | `4Dh` | Move right |
| **Up / Down Arrow** | `48h` / `50h` | Move title menu highlight |
| **Space** | `39h` | Jump (ground only; hold for higher jump) |
| **Left Shift** | `2Ah` | Run (raises speed limit from 1.5 to 2.5 px/frame) |
| **P** | `19h` | Pause / resume |
| **Enter** | `1Ch` | Select menu option / continue on end screens |
| **Esc** | `01h` | Return to Title (from Playing/Paused) / exit to DOS (from Title) |

### Debug Keys (for Testing & Viva Demo)

| Key | Scan Code | Action |
|---|---|---|
| **R** | `13h` | Reset the current level (`ResetLevel`) |
| **T** | `14h` | Set the level clock to `5` seconds (tests red warning & timeout death) |
| **C** | `2Eh` | Set the coin counter to `99` (next coin triggers 100-coin extra life) |

---

## Memory Layout & Technical Choices

- **Program segment:** `MARIO.COM` runs as a single 64 KB segment (`ORG 100h`, `DS = ES = SS = CS`, `SP = 0FFFEh`) containing all code, sprite bitmaps, level maps, and data.
- **Off-screen frame buffer:** A full 320×200 VGA frame requires 64,000 bytes (`0FA0h` paragraphs) and cannot share the `.COM` segment. At startup (`alloc_buffer` in `src/buffer.inc`), the program shrinks its own DOS memory block to 64 KB (`INT 21h, AH=4Ah, BX=1000h`) and allocates a second 64,000-byte segment via `INT 21h, AH=48h, BX=0FA0h`, storing its segment in `[frame_seg]`. Every frame is cleared with `REP STOSW` and copied to `0A000h` with `REP MOVSW` once per 30 Hz timer tick.
- **Dual level maps:** `original_map` (720 bytes, read-only) and `working_map` (720 bytes, modified during gameplay) live in `src/level.inc`. Restarting restores the level in one block copy (`REP MOVSB`).
- **Interrupt handling:** Custom `INT 09h` keyboard handler (`src/keyboard.inc`) reads port `60h`, ignores `E0h` extended prefixes, and maintains a 128-byte simultaneous key-state table. Custom `INT 08h` timer handler (`src/timer.inc`) reprograms PIT channel 0 to 30 Hz and chains to the original BIOS handler at ~18.2 Hz. Both vectors and the PIT divisor are restored on every exit path.

---

## Game States

The game is driven by a 9-state jump table (`state_jump_table` in `src/states.inc`):

1. **TITLE:** Game banner, decorative Mario and Goomba, and `START GAME` / `EXIT` menu (`Up`/`Down`/`Enter`/`Esc`).
2. **PLAYING:** Runs the 10-step per-frame loop paced by `wait_for_tick` (input, physics, enemies/mushrooms, collisions/blocks/coins, clock/invulnerability, death/flag checks, camera update, render, present).
3. **PAUSED:** Freezes gameplay updates and displays the `PAUSED` overlay (`P` resumes, `Esc` returns to Title).
4. **DYING:** Plays the 1.5-second jumping-pose death animation (upward hop for enemy/time death, drop for pit death) with collisions disabled.
5. **LIFE LOST:** Displays `WORLD 1-1`, Mario sprite, remaining lives, and `LIVES LEFT` for 2 seconds before calling `ResetLevel`.
6. **WIN SEQUENCE:** Snaps Mario to the flagpole, slides down (~1 s), walks right (~1 s), and adds `time_left × 50` bonus points.
7. **LEVEL COMPLETE:** Displays pre-bonus score, coins, time left, time bonus, and final score (`Enter` returns to Title).
8. **GAME OVER:** Displays final score, coins, and remaining time (`Enter` returns to Title).
9. **EXIT:** Terminates the main loop, restores timer and keyboard interrupts, switches back to text mode `03h`, and exits cleanly to DOS (`INT 21h, AH=4Ch`).

---

## Deviations, Bonus Features & Known Limitations

### Bonus Features Implemented
- **Mario walking animation** (alternates standing and running frames on ground via `timer_ticks`).
- **Low-time red warning** (`TIME` switches to bright red when below 100 seconds).
- **Custom VGA palette** (registers `32..48` loaded via `INT 10h, AX=1012h` for richer sprites while preserving default VGA colours `0..15`).
- **Fast tile blitting** (`blit_tile16` uses `REP MOVSW` for opaque on-screen tiles).
- **`?`-block pop-up coin animation** (18-frame rising coin effect).

### Deviations from Manual
- **Initial acceleration step (`src/physics.inc`):** Moving from standstill starts at `±1.0 px/frame` (`±0100h`) for snappier response rather than accelerating from `0` by `WALK_ACCEL` (`0020h`).
- **Level layout (`src/level.inc`):** Pipe #2 (cols 30–32) is 3 tiles wide (3 tiles tall) and brick clusters include embedded `?` blocks (6 brick tiles total).
- **Level Complete formatting (`src/states.inc`):** Displays `TIME LEFT <n> x 50` and `TIME BONUS +<bonus>` on separate lines; no castle sprite is drawn at the end (Mario walks right for 1 second as permitted by Section 5.11).

### Known Limitations
- **Goomba ledge check (`src/enemies.inc`):** Edge-turn logic does not filter by `ENEMY_TYPE == ENEMY_KOOPA`, so Goombas currently turn around at pit edges instead of walking off.
- **Pause timer sync (`src/states.inc`):** `state_paused` does not call `clock_resync` (`src/timer.inc`), so elapsed pause time is deducted when resuming.
- **8.3 include filenames (`src/mario.asm`):** Uses Windows/DOS 8.3 short names (`consta~1.inc`, `collis~1.inc`). On systems with 8.3 names disabled, assemble inside DOSBox or rename them to true 8.3 filenames.
- **Calling conventions:** Several game-logic procedures read global variables or registers instead of passing inputs through the stack, and `alloc_buffer` does not preserve `BX`.
- **Debug key `R`:** Calls `ResetLevel` on every frame while held rather than on a rising edge.

---

## Repository Structure

```text
Super-Mario/
├── build.bat                                      # Assemble src\mario.asm -> MARIO.COM
├── run.bat                                        # Run MARIO.COM in DOSBox 0.74-3
├── debug.bat                                      # Debug MARIO.COM with AFD in DOSBox
├── MARIO.COM                                      # Built executable (project root)
├── COAL_Project_BAI_A_25F-0055_25F-0065.docx      # Project report (Word)
├── README.md                                      # Project documentation
├── src/                                           # x86 Assembly source files (17 files)
│   ├── mario.asm                                  # Main entry point & loop
│   ├── constants.inc, data.inc                    # Constants & variables
│   ├── video.inc, buffer.inc, level.inc           # VGA, frame buffer & 60x12 map
│   ├── sprite.inc, sprdata.inc, camera.inc        # Sprites, palette & scrolling
│   ├── keyboard.inc, timer.inc                    # INT 09h & INT 08h handlers
│   ├── physics.inc, collision.inc                 # Fixed-point motion & collisions
│   ├── enemies.inc, blocks.inc                    # Goomba/Koopa AI, blocks & power-ups
│   ├── hud.inc, states.inc                        # 32-bit HUD, font & state machine
│   ├── nasm.exe, AFD.EXE, MARIO.COM               # Bundled DOS tools & build
├── build/                                         # Bundled nasm.exe & AFD.EXE
└── docs/                                          # Project specification PDF
```
