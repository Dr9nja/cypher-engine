#include "ceng-ui.h"
#include "ceng-sdl3-ui.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <stdio.h>

static void new_project(void *user_data)
{
    (void)user_data;
    puts("New project clicked");
}

int main(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO)){
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;

    if (!SDL_CreateWindowAndRenderer(
            "Test UI",
            640,
            480,
            SDL_WINDOW_RESIZABLE,
            &window,
            &renderer)) {
        fprintf(stderr, "Window creation: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    CengUI ui;
    ceng_ui_init(&ui);

}