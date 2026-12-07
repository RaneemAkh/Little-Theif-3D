# Little Thief 3D: The Desk Heist

A compact, single-room 3D puzzle game made with **C++17, OpenGL, FreeGLUT, GLEW and DevIL**. It is intended for the Windows + VS Code workflow described in the project brief.

## Game loop

A tiny masked thief wants the golden coin on a giant desk. Arrange three everyday objects to build a route:

1. Drag the **wooden box** onto the glowing floor marker.
2. Drag the **book** onto the box. The book becomes a higher step only when it overlaps the box correctly.
3. Drag the **ruler** into the gap. With the ruler selected, use `Q` to raise it, `E` to lower it, `T` to tilt it upward, `G` to tilt it downward, and `R` to rotate it around the vertical axis. The bridge activates only when its placement, height and slope match the gap. A useful alignment is ruler centre around `x = -0.5`, `z = 0`, height around `2.1`, and a tilt around `20°` (about five `T` taps from flat).
4. Walk to the box, jump onto it, jump onto the book, then walk up the ruler and reach the coin.

The game has title, play, pause and win states, a restart path, orbit/zoom camera controls, simple platform support and collision checks, textured geometry, character animation, dynamic lighting and original WAV sound assets.

## Controls

| Input | Action |
|---|---|
| `W A S D` / arrow keys | Move the thief on the floor / platforms |
| `Space` | Jump when standing on a surface |
| Left mouse drag | Select and move the box, book or ruler on the floor plane |
| `R` | Rotate the selected object around its vertical axis |
| `T` / `G` | Tilt the selected ruler up / down |
| `Q` / `E` | Raise / lower the selected ruler |
| Right mouse drag | Orbit the camera |
| Mouse wheel | Zoom in / out |
| `Esc` | Pause / resume |
| `R` while paused or after winning | Restart |

The title screen also accepts `Enter` or a click on **START**. The box target is centred near `x = -4, z = 0`; centre the book over it. The game HUD shows the ruler height and tilt while the ruler is selected.

## Windows setup (VS Code)

### 1. Install the tools

Install:

- Visual Studio 2022 Build Tools (or Visual Studio) with **Desktop development with C++**.
- CMake 3.20 or newer.
- Git.
- VS Code and the Microsoft **C/C++** extension.
- vcpkg.

Clone vcpkg to a convenient folder, for example `C:\dev\vcpkg`, then set the `VCPKG_ROOT` user environment variable to that folder. Open a new PowerShell terminal after setting it.

```powershell
cd C:\dev
git clone https://github.com/microsoft/vcpkg.git
.\vcpkg\bootstrap-vcpkg.bat
[Environment]::SetEnvironmentVariable("VCPKG_ROOT", "C:\dev\vcpkg", "User")
```

The project `vcpkg.json` installs the approved dependencies: `freeglut`, `glew`, and `devil`.

### 2. Open and build

Open the **little-thief-3d** folder in VS Code. In a new PowerShell terminal, run:

```powershell
.\scripts\build.ps1
```

The script configures CMake using the vcpkg toolchain and builds the game. The executable is normally:

```text
build\Release\LittleThief3D.exe
```

You can also press **Ctrl+Shift+B** in VS Code to run the configured build task. Use **Run and Debug → Little Thief 3D (Windows)** to launch it with the debugger.

### 3. Run from the correct working directory

CMake copies the `assets` folder into `build`. The application loads textures and WAV files with paths relative to its working directory. The supplied VS Code launch configuration sets that directory to `build` automatically. When launching manually, run the executable with `build` as the working directory.

## Libraries and why they are used

- **OpenGL** — real-time 3D rendering, transformations, lighting, materials and texture coordinates.
- **FreeGLUT** — window/context creation, input callbacks, primitive geometry and the render loop.
- **GLEW** — OpenGL extension loading/initialization.
- **DevIL** — loading the included BMP texture maps.
- **WinMM (`PlaySound`)** — lightweight Windows WAV playback; it is part of Windows and adds no extra third-party audio dependency.
- **GLU** — perspective/look-at helpers, unprojection for mouse picking and simple quadrics.

The renderer uses the fixed-function OpenGL pipeline for clarity and straightforward explanation in a Computer Graphics course. GLEW is initialized at startup as requested. No game engine, advanced physics engine, AI, network code or multi-level framework is used.

## Source layout

```text
src/
  main.cpp       Window creation and FreeGLUT callbacks
  Game.h/.cpp    Game states, input, item placement, support surfaces and win condition
  Renderer.h/.cpp Room, desk, character, object models, lighting, textures and HUD
  Audio.h/.cpp   Optional Windows WAV playback wrapper
assets/
  textures/      BMP texture maps loaded by DevIL
  audio/         Original generated theme and sound effects
.vscode/         VS Code build/debug configuration
scripts/         Windows PowerShell build script
CMakeLists.txt   CMake target and dependency linking
vcpkg.json       vcpkg dependency manifest
```

## Notes for the first run

- Use a desktop machine with a working OpenGL driver; a VM or Remote Desktop session may expose a limited software renderer.
- If CMake cannot find a library, confirm `VCPKG_ROOT` and reopen the VS Code terminal so the environment variable is refreshed.
- If the title screen opens but textures are missing, confirm the working directory is `build` and that `build/assets` exists.
- Music and sound effects use Windows' built-in `PlaySound` API. On non-Windows builds the game remains playable but the audio wrapper is silent.
- The code is kept deliberately small and commented so the group can inspect, modify and explain it. Please make sure every member understands the actual implementation before the oral discussion.
