#pragma once

#include "chip8.h"
#include <SDL2/SDL.h>
#include <deque>
#include <map>

#define REAL_SCREEN_WIDTH 640
#define REAL_SCREEN_HEIGHT 320
#define PIXEL_COLOR 0x00BB5500

class IO_SDL {
    public:
        IO_SDL();
        ~IO_SDL();
        void wait(uint32_t delay);
        void clear_screen();
        void put_sprite(const uint8_t* screen, int x, int y, int w, int h);
        uint8_t get_chip8_key();
        uint32_t get_timestamp();
        bool get_user_quit();
        void handle_events();
        bool key_is_down(uint8_t key);

    private:
        bool user_quit;
        SDL_Window* win;
        SDL_Renderer* renderer;
        SDL_Texture* texture;
        std::deque<uint8_t> chip8_keybuffer;
        bool keydown[16];
};