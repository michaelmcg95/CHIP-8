#include "io_sdl.h"

// Constructor
IO_SDL::IO_SDL() {
    user_quit = false;
    // Start SDL
    SDL_Init(SDL_INIT_VIDEO);

    // Create window
    win = SDL_CreateWindow("CHIP-8 VM", SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED, REAL_SCREEN_WIDTH, REAL_SCREEN_HEIGHT, 0);
    
    // Create rendering context
    renderer = SDL_CreateRenderer(win, -1, 0);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);

    // Create texture for VM screen
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING, VIRT_SCREEN_WIDTH, VIRT_SCREEN_HEIGHT);
}

IO_SDL::~IO_SDL() {
    SDL_Quit();
}

void IO_SDL::wait(uint32_t delay) {
    SDL_Delay(delay);
}

// check if for request to quit program
bool IO_SDL::get_user_quit() {
    return user_quit;
}

// check event queue
void IO_SDL::handle_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            user_quit = true;
        }
    }
}

// get millisec since SDL_Init called
uint32_t IO_SDL::get_timestamp() {
    return SDL_GetTicks();
}

void IO_SDL::clear_screen() {
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
}

// Draw the sprite loacted at addr
void IO_SDL::put_sprite(const uint8_t* virt_screen, int x, int y, int w, int h) {
    SDL_Rect rect;
    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;

    // create pixel data for the sprite
    uint32_t pixels[MAX_SPRITE_SIZE];
    uint32_t* dest = pixels;
    const uint8_t* src = virt_screen + y * VIRT_SCREEN_WIDTH + x;
    uint8_t to_next_row = VIRT_SCREEN_WIDTH - w;
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            *dest = *src ? PIXEL_COLOR : 0x00000000;
            ++src;
            ++dest;
        }
        src += to_next_row;
    }

    // copy sprite to display
    SDL_UpdateTexture(texture, &rect, (void*) pixels, w * 4);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

int IO_SDL::get_chip8_key() {
    return 0;
}

// int main() {
//     IO_SDL io = IO_SDL();
//     uint8_t screen[VIRT_SCREEN_HEIGHT * VIRT_SCREEN_WIDTH];
//     screen[1 * VIRT_SCREEN_WIDTH + 1] = 1;
//     screen[1 * VIRT_SCREEN_WIDTH + 2] = 0;
//     screen[2 * VIRT_SCREEN_WIDTH + 1] = 0;
//     screen[2 * VIRT_SCREEN_WIDTH + 2] = 1;
//     io.put_sprite(screen, 1, 1, 2, 2);
//     return 0;
// }