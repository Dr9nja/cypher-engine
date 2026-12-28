#include "ceng-sdl3-ui.h"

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

    default:
        return;
    }
    
    ceng_ui_handle_event(ui, &translated);
}