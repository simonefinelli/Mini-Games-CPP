/**
 * @file main.cpp
 * @brief Stickman: a 2D action platformer starring a stick figure (prototype).
 *
 * The stickman runs and jumps across a test level. Physics run at a fixed
 * 60 updates per second, independent of how fast frames are drawn.
 *
 * @author SimoX
 * @date 2026-12-18
 */

#include <SDL2/SDL.h>
#include <algorithm>
#include "Config.h"
#include "Level.h"
#include "Player.h"
#include "Renderer.h"
#include "Screen.h"
#include "StickFigure.h"

namespace {

/**
 * Read which keys are held right now. Unlike a terminal, SDL knows when a key
 * is released, so "hold to run" and "hold to jump higher" work properly.
 */
InputState read_input() {
    const Uint8* keys = SDL_GetKeyboardState(nullptr);

    InputState input;
    input.left = keys[SDL_SCANCODE_LEFT] or keys[SDL_SCANCODE_A];
    input.right = keys[SDL_SCANCODE_RIGHT] or keys[SDL_SCANCODE_D];
    input.jump = keys[SDL_SCANCODE_SPACE] or keys[SDL_SCANCODE_UP] or keys[SDL_SCANCODE_W];
    input.run = keys[SDL_SCANCODE_LSHIFT] or keys[SDL_SCANCODE_RSHIFT];
    return input;
}

}  // namespace

int main(int /*argc*/, char* /*argv*/[]) {
    Screen screen;
    if (!screen.init(SCREEN_WIDTH, SCREEN_HEIGHT, MAGNIFICATION)) return 1;

    Level level = Level::make_test_level(LEVEL_COLS, LEVEL_ROWS);
    Player player(level.spawn_point());
    stickman::Animator animator;
    Renderer renderer(screen);

    const double step = 1.0 / UPDATES_PER_SECOND;
    const double counter_frequency = static_cast<double>(SDL_GetPerformanceFrequency());
    Uint64 previous_time = SDL_GetPerformanceCounter();
    double accumulator = 0.0;

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN and event.key.keysym.sym == SDLK_ESCAPE) running = false;
        }

        // Fixed timestep: run as many 1/60 s physics steps as real time requires
        const Uint64 now = SDL_GetPerformanceCounter();
        accumulator += std::min(0.25, (now - previous_time) / counter_frequency);  // avoid a spiral after a pause
        previous_time = now;

        const InputState input = read_input();
        while (accumulator >= step) {
            player.update(static_cast<float>(step), input, level);
            animator.update(static_cast<float>(step), player);
            accumulator -= step;
        }

        renderer.draw_frame(level, player, animator, static_cast<float>(accumulator / step));
        screen.swap_screens();

        // Sleep until the next physics step is due instead of spinning the CPU
        const double time_left = step - accumulator;
        if (time_left > 0.002) SDL_Delay(static_cast<Uint32>((time_left - 0.001) * 1000.0));
    }

    return 0;
}
