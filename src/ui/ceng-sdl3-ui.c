#include "ceng-sdl3-ui.h"

#if defined(__linux__)
#include <stdio.h>
#endif

void ceng_sdl3_ui_handle_event(CengUI *ui, const SDL_Event *event)
{
    CengUIEvent translated;

    switch (event->type)
    {
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event->button.button != SDL_BUTTON_LEFT) {
            return;
        }

        translated.type = CENG_UI_POINTER_DOWN;
        translated.x = event->button.x;
        translated.y = event->button.y;
        break;
    
    case SDL_EVENT_MOUSE_BUTTON_UP:
         if (event->button.button != SDL_BUTTON_LEFT) {
            return;
        }

        translated.type = CENG_UI_POINTER_UP;
        translated.x = event->button.x;
        translated.y = event->button.y;
        break;

    case SDL_EVENT_MOUSE_MOTION:
        translated.type = CENG_UI_POINTER_MOVE;
        translated.x = event->motion.x;
        translated.y = event->motion.y;
        break;
    
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        translated.type = CENG_UI_POINTER_LEAVE;
        translated.x = 0;
        translated.y = 0;
        break;

    default:
        return;
    }
    
    ceng_ui_handle_event(ui, &translated);
}

bool ceng_sdl3_ui_draw(
    SDL_Renderer *renderer,
    const CengUIDrawCommand *commands,
    size_t count
){
    for (size_t i = 0; i < count; i++){
        const CengUIDrawCommand *command = &commands[i];

        if (!SDL_SetRenderDrawColor(
                renderer,
                command->color.r,
                command->color.g,
                command->color.b,
                command->color.a)) {
            return false;
        }

        if (command->type == CENG_UI_DRAW_RECT){
            SDL_FRect rect = {
                command->rect.x,
                command->rect.y,
                command->rect.width,
                command->rect.height
            };

            if (!SDL_RenderFillRect(renderer, &rect)){
                return false;
            }
        }else if (command->type == CENG_UI_DRAW_TEXT){
            if (!SDL_RenderDebugText(
                    renderer,
                    command->rect.x,
                    command->rect.y,
                    command->text)){
                return false;
            }
        }
    }

    return true;
}

int ceng_sdl3_ui_run(
    CengUI *ui,
    const char *title,
    int width,
    int height
){
   if (!ui || !title || width <= 0 || height <= 0){
        fprintf(stderr, "Invalid UI runtime arguments\n");
        return 1;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)){
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;

    if (!SDL_CreateWindowAndRenderer(
            title, width, height, SDL_WINDOW_RESIZABLE,
            &window, &renderer)){
        fprintf(stderr, "Window creation: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    bool running = true;
    int exit_code = 0;
    Uint64 previous_ticks = SDL_GetTicks();

    while (running){
        int window_width, window_height;

        if (!SDL_GetWindowSize(window, &window_width, &window_height)){
            fprintf(stderr, "Window size: %s\n", SDL_GetError());
            exit_code = 1;
            break;
        }

        if (window_width > 0 && window_height > 0){
            ceng_ui_resize(ui, (float)window_width, (float)window_height);

            if (!SDL_SetRenderLogicalPresentation(
                    renderer,
                    window_width,
                    window_height,
                    SDL_LOGICAL_PRESENTATION_STRETCH)){
                fprintf(stderr, "Logical presentation: %s\n", SDL_GetError());
                exit_code = 1;
                break;
            }
        }

        SDL_Event event;

        while (SDL_PollEvent(&event)){
            if (event.type == SDL_EVENT_QUIT){
                running = false;
            }else{
                ceng_sdl3_ui_handle_event(ui, &event);
            }
        }

        if (!running){
            break;
        }

        if (window_width <= 0 || window_height <= 0){
            SDL_Delay(16);
            continue;
        }

        Uint64 current_ticks = SDL_GetTicks();
        float delta_seconds =
            (float)(current_ticks - previous_ticks) / 1000.0f;
        previous_ticks = current_ticks;

        ceng_ui_update(ui, delta_seconds);

        CengUIDrawCommand commands[
            CENG_UI_MAX_BUTTONS * 2 + CENG_UI_MAX_LABELS
        ];

        size_t count = ceng_ui_build_draw_commands(
            ui, commands, CENG_UI_MAX_BUTTONS * 2 + CENG_UI_MAX_LABELS
        );

        if (!SDL_SetRenderDrawColor(renderer, 23, 25, 35, 255) ||
            !SDL_RenderClear(renderer) ||
            !ceng_sdl3_ui_draw(renderer, commands, count) ||
            !SDL_RenderPresent(renderer)){
            fprintf(stderr, "Rendering: %s\n", SDL_GetError());
            exit_code = 1;
            break;
        }

        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return exit_code;
}