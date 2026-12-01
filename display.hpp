#pragma once

#include <SDL2/SDL.h>
#include <array>
#include <cstdint>
#include <iostream>

class Display
{
  public:
    Display() : window(nullptr), renderer(nullptr), texture(nullptr)
    {
        if (SDL_Init(SDL_INIT_VIDEO) < 0)
        {
            throw std::runtime_error(std::string("SDL_Init failed: ") + SDL_GetError());
        }

        window = SDL_CreateWindow("CHIP-8 Emulator",
                                  SDL_WINDOWPOS_CENTERED,
                                  SDL_WINDOWPOS_CENTERED,
                                  64 * scale, 32 * scale,
                                  SDL_WINDOW_SHOWN);
        if (!window)
            throw std::runtime_error(SDL_GetError());

        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
        if (!renderer)
            throw std::runtime_error(SDL_GetError());

        texture = SDL_CreateTexture(renderer,
                                    SDL_PIXELFORMAT_RGBA8888,
                                    SDL_TEXTUREACCESS_STREAMING,
                                    64, 32);
        if (!texture)
            throw std::runtime_error(SDL_GetError());
    }

    ~Display()
    {
        if (texture)
            SDL_DestroyTexture(texture);
        if (renderer)
            SDL_DestroyRenderer(renderer);
        if (window)
            SDL_DestroyWindow(window);
        SDL_Quit();
    }

    void draw(const std::array<uint8_t, 64 * 32>& graphics)
    {
        // Convert 1-bit CHIP-8 graphics to 32-bit RGBA pixels
        std::array<uint32_t, 64 * 32> pixels{};
        for (size_t i = 0; i < graphics.size(); ++i)
        {
            pixels[i] = graphics[i] ? 0xFFFFFFFF : 0x000000FF; // white or black
        }

        SDL_UpdateTexture(texture, nullptr, pixels.data(), 64 * sizeof(uint32_t));
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
    }

  private:
    SDL_Window*          window;
    SDL_Renderer*        renderer;
    SDL_Texture*         texture;
    static constexpr int scale = 10; // scale up window for visibility
};
