#ifndef CENG_SDL3_UI_H
#define CENG_SDL3_UI_H

#include "ceng-ui.h"

#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

void ceng_sdl3_ui_handle_event(CengUI *ui, const SDL_Event *event);

bool ceng_sdl3_ui_draw(
    SDL_Renderer *renderer,
    const CengUIDrawCommand *commands,
    size_t count
);

//CengUI runtime

int ceng_sdl3_ui_run(
    CengUI *ui,
    const char *title,
    int width,
    int height
);

#ifdef __cplusplus
}
#endif

#endif