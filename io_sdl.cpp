#include "io_sdl.h"

std::map<SDL_Scancode, uint8_t> chip8_keymap {
    {SDL_SCANCODE_A, 0xA},
    {SDL_SCANCODE_B, 0xB},
    {SDL_SCANCODE_C, 0xC},
    {SDL_SCANCODE_D, 0xD},
    {SDL_SCANCODE_E, 0xE},
    {SDL_SCANCODE_F, 0xF},
    {SDL_SCANCODE_0, 0x0},
    {SDL_SCANCODE_1, 0x1},
    {SDL_SCANCODE_2, 0x2},
    {SDL_SCANCODE_3, 0x3},
    {SDL_SCANCODE_4, 0x4},
    {SDL_SCANCODE_5, 0x5},
    {SDL_SCANCODE_6, 0x6},
    {SDL_SCANCODE_7, 0x7},
    {SDL_SCANCODE_8, 0x8},
    {SDL_SCANCODE_9, 0x9},
    {SDL_SCANCODE_KP_0, 0x0},
    {SDL_SCANCODE_KP_1, 0x1},
    {SDL_SCANCODE_KP_2, 0x2},
    {SDL_SCANCODE_KP_3, 0x3},
    {SDL_SCANCODE_KP_4, 0x4},
    {SDL_SCANCODE_KP_5, 0x5},
    {SDL_SCANCODE_KP_6, 0x6},
    {SDL_SCANCODE_KP_7, 0x7},
    {SDL_SCANCODE_KP_8, 0x8},
    {SDL_SCANCODE_KP_9, 0x9},
};

// Constructor
IO_SDL::IO_SDL()
: keydown{false}
{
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
    SDL_Scancode keycode;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            user_quit = true;
        }
        if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
            // keyboard event
            keycode = event.key.keysym.scancode;

            // check if chip8 key
            if (chip8_keymap.find(keycode) != chip8_keymap.end()) {
                if (event.key.repeat) {
                    // ignore repeat keys
                    return;
                }
                // look up the chip-8 key
                uint8_t chip8_key = chip8_keymap[keycode];

                if (event.type == SDL_KEYDOWN) {
                    // put the key in the buffer
                    chip8_keybuffer.push_back(chip8_key);
                    // report that key is held down
                    keydown[chip8_key] = true;
                } else {
                    // key released
                    keydown[chip8_key] = false;
                }
            } else {
                // TODO: emulator key
            }
        }
    }
}

// check if key is down
bool IO_SDL::key_is_down(uint8_t key) {
    if (key < 16) {
        return keydown[key];
    }
    return false;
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

// get chip-8 key from buffer
uint8_t IO_SDL::get_chip8_key() {
    if (chip8_keybuffer.empty()) {
        return NO_KEY_READY;
    }
    uint8_t key = chip8_keybuffer.front();
    chip8_keybuffer.pop_front();
    return key;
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