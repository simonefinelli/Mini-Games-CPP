# Stickman

A 2D action platformer starring a blue stick figure. Everything is drawn with
smooth shapes (thick round-ended lines, circles, polygons and gradients) by the
`Graphics` library in `Arcade/libs`, in its own SDL window at 1280x720.

This is the first prototype: the stickman runs, dashes and jumps across a test level
with raised blocks and floating platforms, in front of a warm sunset landscape
that scrolls in layers (parallax).

## Controls
| Key | Action |
|---|---|
| ← / → or A / D | Move |
| Shift (hold) | Run |
| Space, W or ↑ | Jump (hold for a higher jump) |
| Tap ← / → twice quickly | Dash (also once per jump, in mid-air) |
| Esc | Quit |

## Build and run
The game uses the libraries in `Arcade/libs`. Vec2D and Shapes must be built
first (see their folders); Graphics must be rebuilt whenever it changes.

```bash
sudo apt install libsdl2-dev cmake ninja-build g++

# Graphics library (smooth shapes, gradients, text)
cd Arcade/libs/Graphics
cmake --preset "Configure preset for Release purpose"
cmake --build build/Release

# The game
cd ../../Stickman
cmake --preset "Configure preset for Release purpose"
cmake --build build/Release
./build/Release/Stickman
```

## How it is organised
| File | What it does |
|---|---|
| `include/Config.h` | Window size, tile size and level size |
| `src/StickFigure.cpp` | The stickman's skeleton: body proportions, the poses (idle, anime dash, jump, fall) as joint angles, and the animator that blends between them |
| `src/Level.cpp` | The test level (ground, raised blocks, platforms) and the scenery layers |
| `src/Player.cpp` | Movement physics and tile collisions |
| `src/Renderer.cpp` | Draws the sky, scenery, tiles, stickman and HUD; the camera follows the player |
| `src/main.cpp` | Window, keyboard input and the fixed-timestep game loop |

### Changing a pose
A pose is one angle per body segment, in degrees, measured from "straight
down"; positive means forward (towards where he faces). For example
`front_leg = {62, -6}` is a front knee bent forward: the thigh points forward,
the shin comes back down. Poses are written facing right and mirrored for left.

While running, the legs follow a fast run cycle instead (`run_leg` in
`StickFigure.cpp`): the faster he goes, the faster they spin, while the hip
stays at a steady height (`hip_lock`) so the body doesn't bob. Change
`PIXELS_PER_CYCLE` to make the legs faster (smaller) or slower (bigger).

The dash itself (speed, duration, double-tap window) is tuned in `Player.cpp`
(`DASH_TIME`, `DOUBLE_TAP_TIME`, `DASH_COOLDOWN`) and `Player.h` (`DASH_SPEED`).
