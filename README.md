# Gravity Sokoban

A multi-floor 3D (Z-axis) **Sokoban** puzzle game built in **C++17** and **SFML 3**, featuring stacked floor layers connected by stairs, holes, and lift pads, interactive environmental hazards, custom sprites, and layer-reactive audio.

---

## Authors & Contributions
* **Farooq** — Core OOP entity hierarchy (`BoardObject`, `Wall`, `Box`, `Player`, `Door`), 2D grid math (`Vector2D`), multi-floor game engine & Z-axis physics (`Level`), and shared unit checks.
* **Nisma** — SFML 3 UI & game loop (`main.cpp`), sprite/font asset pipeline (`SpriteAssets`), audio system (`SoundManager`), level design (`LevelData`), board/ASCII rendering (`Level::render`, `drawAsciiToConsole`), and automated tests (`Tests`).

---

## Gameplay Features
* **5 Multi-Floor Puzzle Levels:** Levels 1–4 span 2 Z-floors, and Level 5 is a 3-floor tower. Every target pad (`.`) across **every** floor must be covered by a box to unlock the Z-Door (`D`).
* **Z-Axis Layer Transitions:**
  * **Stairs Up (`^`) / Down (`v`):** Move the player between floors (when unobstructed).
  * **Hole (`H`):** Drops a pushed box down one floor if the landing tile below is open (players cannot walk into holes).
  * **Lift Pad (`P`):** Launches a pushed box up one floor if the landing tile above is open.
* **Hazards:**
  * **Water (`~`):** Makes a box wet so the next push slips **90° left**.
  * **Lava (`L`):** Burns and destroys any box pushed onto it (press `R` to reset), and blocks player movement.
  * **Bush (`B`):** Traps a box; push **3 times in the same direction** to push it free.
* **Character Select & Undo:** Play as **Boy** or **Girl**, and undo moves (`Z` / `Backspace`) across both X/Y positions, Z-floors, and hazard states.
* **Dynamic Audio (`SoundManager`):** Switches smoothly between the base piano/marimba theme (`bgm_main.mp3` on the Main Menu and Floor 1) and the upper-layer music-box theme (`bgm_upper_layer.mp3` on Floor 2/3), plus sound effects for goals/stairs/unlocks, door teleportation, hole drops, lift pads, lava, and water.

---

## Controls

### Main Menu
* **`1` / `Enter`** — Start Level 1 (or click **Play Level 1**)
* **`2` – `5`** — Jump directly to Levels 2–5 (or click **Play Level 2..5**)
* **`C`** or click a character card — Toggle between **Boy** and **Girl**
* **`Esc`** — Close the game

### In-Game
* **`W A S D`** or **Arrow Keys** — Move / Push boxes
* **`Z`** / **`Backspace`** or **Undo [Z]** — Undo last move
* **`R`** or **Reset [R]** — Reset current level
* **`N`** or **Lvl X [N]** — Load the next level
* **`M`** or **Menu [M]** — Return to the Main Menu

---

## Requirements & Building

* **Compiler:** C++17 (tested with GCC / MinGW-w64 under MSYS2 UCRT64)
* **Build System:** CMake 3.20+ & Ninja
* **Library:** **SFML 3** (`Audio`, `Graphics`, `Window`, `System`)

### Windows PowerShell (Quick Launch)
```powershell
cd "E:\downloads\Gravity_Sokoban"
.\run.bat
```
Run headless self-checks without opening the window:
```powershell
.\run.bat --test
```

### MSYS2 UCRT64 Shell
```bash
cd /e/downloads/Gravity_Sokoban
cmake -S . -B build-win -G Ninja && cmake --build build-win && ./build-win/Gravity_Sokoban.exe
```
Headless test mode:
```bash
./build-win/Gravity_Sokoban.exe --test
```

*(Note: If you move the project folder to a new path, delete `build-win/` before re-running so CMake regenerates fresh paths.)*

---

## Project Structure
```text
├── CMakeLists.txt              # CMake + SFML 3 build configuration
├── run.bat                     # Windows build & run script
├── UML.svg                     # UML class diagram
└── Gravity_Sokoban/
    ├── main.cpp                # SFML window, main menu, HUD, and event loop
    ├── Vector2D.h / .cpp       # 2D coordinates, arithmetic, and directions
    ├── BoardObject.h / .cpp    # Abstract base class (draw, update, OnInteract, clone)
    ├── Wall.h / .cpp           # Static immovable obstacle
    ├── Box.h / .cpp            # Pushable crate with Lava, Water, and Bush states
    ├── Player.h / .cpp         # Player state and character selection
    ├── Door.h / .cpp           # Level portal unlocking when all goals are solved
    ├── Level.h / .cpp          # Multi-floor board logic, transitions, and rendering
    ├── LevelData.h / .cpp      # Built-in ASCII floor maps for Levels 1–5
    ├── SpriteAssets.h / .cpp   # PNG sprite and Windows font loader/drawer
    ├── SoundManager.h / .cpp   # SFML 3 sound effects and Z-layer music loader/player
    ├── Tests.h / .cpp          # Automated unit, rule, Z-floor, and asset checks
    ├── sprites/                # 13 transparent PNG game & UI sprites
    └── sounds/                 # 8 .mp3 / .ogg music and sound effect files
```

---

## OOP & SOLID Highlights
* **Inheritance & Runtime Polymorphism:** `Wall`, `Box`, `Player`, and `Door` inherit from abstract `BoardObject`. `Level` updates entities via `BoardObject*` (`obj->update(*this)`) and dispatches tile interactions via `OnInteract(player, *this)` + `dynamic_cast`.
* **Separation of Concerns (SOLID):** Map data (`LevelData`), rendering (`SpriteAssets`), audio (`SoundManager`), tests (`Tests`), and game rules (`Level`) are cleanly decoupled — `Level` emits `SoundEvent` values without importing `<SFML/Audio.hpp>`, keeping all unit tests runnable headless.
