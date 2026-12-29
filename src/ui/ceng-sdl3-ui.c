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