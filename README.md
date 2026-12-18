<h1 align="center">ASTRA: THE LAST DHARMA</h1>

<p align="center">
  <img src="assets/Screenshots/main-menu.png" alt="ASTRA Main Menu" width="850">
</p>

<h3 align="center">THE LEGEND LIVES ON</h3>

<p align="center">
  A cinematic, five-level action game built with C++ and SFML.
</p>
---

## About the Game

**ASTRA: THE LAST DHARMA** is a C++ game project inspired by the eternal struggle between good and evil and the idea of Dharma.

Set in a mystical world, the game takes players through five levels, combining atmospheric environments, enemies, visual effects, music, and a cinematic presentation.

The project focuses on game development fundamentals, object-oriented programming, rendering, collision handling, resource management, and interactive gameplay.

## Game Screenshots

### Cinematic Introduction

![ASTRA Introduction](assets/Screenshots/intro-screen.png)

### Main Menu

![ASTRA Main Menu](assets/Screenshots/main-menu.png)

### Gameplay

| Level 1 | Level 2 |
|---|---|
| ![Level 1](assets/Screenshots/gameplay-level-1.png) | ![Level 2](assets/Screenshots/gameplay-level-2.png) |

| Level 3 | Level 4 |
|---|---|
| ![Level 3](assets/Screenshots/gameplay-level-3.png) | ![Level 4](assets/Screenshots/gameplay-level-4.png) |

### Level 5

![Level 5](assets/Screenshots/gameplay-level-5.png)

### Ending

![ASTRA Ending](assets/Screenshots/ending.png)

## Features

- Five playable levels.
- Cinematic introduction and main menu.
- Multiple enemy and player assets.
- Dedicated boss enemy assets.
- Custom backgrounds and visual environments.
- Background music and sound effects.
- Collision handling.
- HUD and gameplay interface.
- Structured C++ game architecture.
- Custom game artwork and typography.

## Technologies Used

- **C++17** – Core programming language.
- **SFML 3.0.2** – Graphics, window management and multimedia.
- **Xcode** – Development environment.
- **CMake** – Project build configuration.
- **Git & GitHub** – Version control and source management.

## Project Structure

```text
ASTRA-The-Last-Dharma/
│
├── ASTRA.xcodeproj/
│
├── assets/
│   ├── background/
│   ├── boss/
│   ├── enemies/
│   ├── fonts/
│   ├── menu/
│   ├── music/
│   ├── player/
│   ├── screenshots/
│   ├── sfx/
│   └── story/
│
├── BackgroundRenderer.cpp
├── BackgroundRenderer.hpp
├── Bullet.cpp
├── Bullet.hpp
├── Collision.cpp
├── Collision.hpp
├── Enemy.cpp
├── Enemy.hpp
├── Game.cpp
├── Game.hpp
├── HUD.cpp
├── HUD.hpp
├── Player.cpp
├── Player.hpp
├── ResourceManager.cpp
├── ResourceManager.hpp
├── Starfield.cpp
├── Starfield.hpp
├── main 2.cpp
└── CMakeLists.txt
```

## Build and Run

### Requirements

- macOS
- Xcode
- SFML 3.0.2
- Apple Silicon or a compatible Mac environment

### Using Xcode

1. Clone the repository:

   ```bash
   git clone https://github.com/Payalswamii/ASTRA-The-Last-Dharma.git
   ```

2. Open the project:

   ```bash
   cd ASTRA-The-Last-Dharma
   open ASTRA.xcodeproj
   ```

3. Select the **ASTRA** scheme in Xcode.

4. Select your Mac as the run destination.

5. Build and run using **⌘R**.

*Note: The Xcode project is the currently verified build route. CMake build instructions will be added after its configuration is aligned with the current source filenames and tested.*

## Development

ASTRA is an ongoing independent game development project. Its architecture separates gameplay systems into dedicated C++ classes for easier maintenance and development.

## Author

Developed independently as a game development project.

---

<p align="center">   <b>ASTRA: THE LAST DHARMA</b><br>   THE LEGEND LIVES ON </p>
