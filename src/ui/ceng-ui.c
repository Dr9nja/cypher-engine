#include "ceng-ui.h"

static CengUIRect button_rect(const CengUI *ui, size_t index)
{
    float width = ui->width - 40.0f; //float numberrr

    if (width < 0.0f){width = 0.0f;}

    return (CengUIRect){
        .x = 20.0f,
        .y = 20.0f + (float)index * 48.0f, //using linear equation to find y
        .width = width,
        .height = 40.0f
    };
}

static bool contains(CengUIRect rect, float x, float y)
{
    return x >= rect.x &&
           y >= rect.y &&
           x < rect.x + rect.width &&
           y < rect.y + rect.height;
}

void ceng_ui_resize(CengUI *ui, float width, float height)
{
    ui->width = width;
    ui->height = height;
}

bool ceng_ui_add_button(CengUI *ui, CengUIButton button)
{
    if (ui->button_count >= CENG_UI_MAX_BUTTONS || !button.label){
        return false;
    }

    ui->buttons[ui->button_count++] = button;
    return true;
}

void ceng_ui_handle_event(CengUI *ui, const CengUIEvent *event)
{
    if (event->type == CENG_UI_POINTER_DOWN){
        ui->pressed_button = -1;

        for (size_t i = 0; i < ui->button_count; i++){
            if (contains(button_rect(ui, i), event->x, event->y)){
                ui->pressed_button = (int)i;
                break;
            }
        }
    }else if (event->type == CENG_UI_POINTER_UP){
        int pressed = ui->pressed_button;
        ui->pressed_button = -1;

        if (pressed < 0 || (size_t)pressed >= ui->button_count){
            return;
        }

        if (contains(button_rect(ui, (size_t)pressed), event->x, event->y)){
            CengUIButton *button = &ui->button_count[pressed];

            if (button->on_click) {
                button->on_click(button->user_data);
            }
        }
    }
}