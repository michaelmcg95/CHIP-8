#pragma once

#include "chip8.h"
#include <SDL2/SDL.h>

#define REAL_SCREEN_WIDTH 640
#define REAL_SCREEN_HEIGHT 320
#define PIXEL_COLOR 0x00BB5500

class IO_SDL {
    public:
        IO_SDL();
        ~IO_SDL();
        void wait(int delay);
        void clear_screen();
        void put_sprite(uint8_t screen[][VIRT_SCREEN_WIDTH], int x, int y, int w, int h);
        int get_chip8_key();
    private:
        SDL_Window* win;
        SDL_Renderer* renderer;
        SDL_Texture* texture;
};