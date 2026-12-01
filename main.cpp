#include "cpu.hpp"
#include <SDL2/SDL.h>
#include <chrono>
#include <iostream>
#include <thread>

constexpr int WINDOW_SCALE = 10u;
constexpr int CHIP8_WIDTH  = 64u;
constexpr int CHIP8_HEIGHT = 32u;

const SDL_Keycode keymap[16] = {
    SDLK_x, SDLK_1, SDLK_2, SDLK_3,
    SDLK_q, SDLK_w, SDLK_e, SDLK_a,
    SDLK_s, SDLK_d, SDLK_z, SDLK_c,
    SDLK_4, SDLK_r, SDLK_f, SDLK_v};

void updateKeys(Cpu& cpu, const Uint8* keystate)
{
    for (auto i = 0u; i < 16u; ++i)
    {
        cpu.keys[i] = keystate[SDL_GetScancodeFromKey(keymap[i])];
    }
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <ROM file>\n";
        return 1;
    }
    std::string romFile = argv[1];
    Cpu         cpu(romFile);

    SDL_Window* window = SDL_CreateWindow(
        "CHIP-8 Emulator",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        CHIP8_WIDTH * WINDOW_SCALE, CHIP8_HEIGHT * WINDOW_SCALE,
        SDL_WINDOW_SHOWN);

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    auto           running   = true;
    constexpr auto hz        = 500000u;
    constexpr auto cycleTime = std::chrono::microseconds(1000000 / hz);

    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                running = false;
            }
        }

        updateKeys(cpu, SDL_GetKeyboardState(nullptr));
        cpu.cycle();

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        for (int y = 0u; y < CHIP8_HEIGHT; ++y)
        {
            for (int x = 0u; x < CHIP8_WIDTH; ++x)
            {
                if (cpu.graphics[x + y * CHIP8_WIDTH])
                {
                    SDL_Rect pixel = {
                        x * WINDOW_SCALE,
                        y * WINDOW_SCALE,
                        WINDOW_SCALE,
                        WINDOW_SCALE};
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }
        SDL_RenderPresent(renderer);

        std::this_thread::sleep_for(cycleTime);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}