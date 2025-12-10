#include <stdio.h>
#include <stdbool.h>
#include <SDL2/SDL.h>

#define SCREEN_RES_X 640
#define SCREEN_RES_Y 480

void error(const char* s) {
    fprintf(stderr, "%s: %s\n", s, SDL_GetError());
}

int main() {
    bool running = true;
    SDL_Event event;
    SDL_Window* win;
    SDL_Renderer* renderer;
    SDL_Texture* texture;

    // Start SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("error initializing SDL\n");
        return -1;
    }

    // Create a window
    win = SDL_CreateWindow("CHIP-8 VM", SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED, SCREEN_RES_X, SCREEN_RES_Y, 0);
    if (win == NULL) {
        error("Error creating window");
    }

    // Create a rendering context
    renderer = SDL_CreateRenderer(win, -1, 0);
    if (renderer == NULL) {
        error("Error creating renderer");
    }

    // Create texture for rendering context
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING, SCREEN_RES_X, SCREEN_RES_Y);
    if (texture == NULL) {
        error("Error creating texture");
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);

    SDL_Rect rect;
    rect.x = 0;
    rect.y = 0;
    rect.w = 20;
    rect.h = 20;

    uint32_t pixels[20 * 20];
    for (int i = 0; i < 400; ++i) {
        pixels[i] = 0x00BB5500;
    }
    SDL_UpdateTexture(texture, &rect, (void*) pixels, 20 * 4);

    // // Lock texture for writing
    // uint32_t* pixels;
    // int pitch;
    // if (SDL_LockTexture(texture, NULL, (void*) &pixels, &pitch) < 0) {
    //     error("Error locking texture");
    // }

    // for (int r = 0; r < 20; ++r) {
    //     for (int c = 0; c < 20; ++c) {
    //         pixels[pitch / 4 * r + c] = 0x00BB5500;
    //     }
    // }

    // SDL_UnlockTexture(texture);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);

    // wait for user to close window
    while (running) {
        SDL_WaitEvent(&event);
        if (event.type == SDL_QUIT) {
            running = false;
        }
    }

    SDL_DestroyWindow(win);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyTexture(texture);
    SDL_Quit();
    return 0;
}