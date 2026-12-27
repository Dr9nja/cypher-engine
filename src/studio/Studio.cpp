#include "studio/Studio.hpp"

#include <SDL3/SDL.h>

#include <iostream>

namespace ceng {

int run_editor() {
    if (!SDL_Init(SDL_INIT_VIDEO)){
            std::cerr << "Error! SDL_Init failed: " << SDL_GetError() << "\n";
            return 1;
    }
    SDL_Window* window = SDL_CreateWindow(
         "Cypher Studio", 960, 540, SDL_WINDOW_RESIZABLE
    );
    if (window == nullptr){
        std::cerr << "Error! SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (renderer == nullptr) {
        std::cerr << "Error! SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT ||
                event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                running = false;
                break;
            }
        }

        if (!running) {
            break;
        }

        if (!SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) ||
            !SDL_RenderClear(renderer) ||
            !SDL_RenderPresent(renderer)) {
            std::cerr << "Error! SDL rendering failed: " << SDL_GetError() << "\n";
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }

        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

} // namespace ceng
