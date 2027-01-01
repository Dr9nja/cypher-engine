#include "ceng-ui.h"
#include "ceng-ui-xml.h"
#include "ceng-ui-style.h"
#include "ceng-sdl3-ui.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <stdio.h>
#include <string.h>

static void new_project(void *user_data)
{
    (void)user_data;
    puts("Play clicked");
}

int main(int argc, char *argv[])
{
    const char *path = argc > 1 ? argv[1] : "tests/ui.xml";
    CengUIDocument document;
    CengUIXMLError error;

    if (!ceng_ui_xml_load(path, &document, &error)){
        fprintf(stderr, "UI XML error at line %lu: %s\n", error.line, error.message);
        return 1;
    }

    const char *style_path = argc > 2 ? argv[2] : "tests/ui.css";
    CengUIStylesheet stylesheet;
    CengUIStyleError style_error;
    if (!ceng_ui_style_load(style_path, &stylesheet, &style_error)){
        fprintf(stderr, "UI style error at line %lu: %s\n",
                style_error.line, style_error.message);
        return 1;
    }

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

    for (size_t i = 0; i < document.count; ++i) {
        CengUIElement *element = &document.elements[i];
        if (element->type == CENG_UI_ELEMENT_LABEL) {
            CengUILabel label = {
                .text = element->text,
                .color = {255, 255, 255, 255}
            };

            ceng_ui_style_label(&stylesheet, element->id, &label);

            if (!ceng_ui_add_label(&ui, label)) {
                fprintf(stderr, "Cannot add label\n");
                SDL_DestroyRenderer(renderer);
                SDL_DestroyWindow(window);
                SDL_Quit();
                return 1;
            }
            continue;
        }

        if (element->type != CENG_UI_ELEMENT_BUTTON) {
            continue;
        }

        CengUIButton button = {
            .label = element->text,
            .background = {98, 70, 234, 255},
            .foreground = {255, 255, 255, 255},
            .on_click = strcmp(element->id, "new-project") == 0 ? new_project : NULL,
            .user_data = NULL
        };

        ceng_ui_style_button(&stylesheet, element->id, &button);

        if (!ceng_ui_add_button(&ui, button)){
            fprintf(stderr, "Cannot add button: %s\n", element->id);
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }
    }

    bool running = true;
    int exit_code = 0;

    Uint64 previous_ticks = SDL_GetTicks();

    while (running) {
        int width, height;

        if (!SDL_GetWindowSize(window, &width, &height)){
            fprintf(stderr, "Window size: %s\n", SDL_GetError());
            exit_code = 1;
            break;
        }

        if (width > 0 && height > 0) {
            ceng_ui_resize(&ui, (float)width, (float)height);

            if (!SDL_SetRenderLogicalPresentation(
                    renderer, width, height, SDL_LOGICAL_PRESENTATION_STRETCH)){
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
                ceng_sdl3_ui_handle_event(&ui, &event);
            }
        }

        if (!running) {
            break;
        }

        if (width <= 0 || height <= 0) {
            SDL_Delay(16);
            continue;
        }

        Uint64 current_ticks = SDL_GetTicks();
        float delta_seconds = (float)(current_ticks - previous_ticks) / 1000.0f;
        previous_ticks = current_ticks;

        ceng_ui_update(&ui, delta_seconds);

        CengUIDrawCommand commands[CENG_UI_MAX_BUTTONS * 2 + CENG_UI_MAX_LABELS];

        size_t count = ceng_ui_build_draw_commands(
            &ui, commands, CENG_UI_MAX_BUTTONS * 2 + CENG_UI_MAX_LABELS
        );

        if (!SDL_SetRenderDrawColor(renderer, 23, 25, 35, 255) || 
            !SDL_RenderClear(renderer) ||
            !ceng_sdl3_ui_draw(renderer, commands, count) ||
            !SDL_RenderPresent(renderer)) {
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