#include "ceng-ui.h"

static CengUIRect button_rect(const CengUI *ui, size_t index)
{
    float width = ui->width - 40.0f; //float numberrr

    if (width < 0.0f){width = 0.0f;}

    return (CengUIRect){
        .x = 20.0f,
        .y = 20.0f + (float)ui->button_rows[index] * 48.0f, //using linear equation to find y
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

static void update_hover(CengUI *ui)
{
    ui->hovered_button = -1;

    if (!ui->pointer_inside){
        return;
    }

    for (size_t i = 0; i < ui->button_count; ++i){
        if (contains(button_rect(ui, i), ui->pointer_x, ui->pointer_y)){
            ui->hovered_button = (int)i;
            break;
        }
    }
}

static bool same_color(CengUIColor a, CengUIColor b)
{
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

static unsigned char interpolate_channel(
    unsigned char from,
    unsigned char to,
    double amount
){
    double value = (double)from + ((double)to - (double)from) * amount;

    if (value <= 0.0){
        return 0;
    }

    if (value >= 255.0){
        return 255;
    }

    return (unsigned char)(value + 0.5);
}

static CengUIColor interpolate_color(
    CengUIColor from,
    CengUIColor to,
    float amount
){
    return (CengUIColor){
        .r = interpolate_channel(from.r, to.r, amount),
        .g = interpolate_channel(from.g, to.g, amount),
        .b = interpolate_channel(from.b, to.b, amount),
        .a = interpolate_channel(from.a, to.a, amount)
    };
}

/* one coordinate cubic bézier function by the tutorial from
https://www.malinc.se/m/MakingABezierSpline.php */
static float cubic_bezier(float t, float p1, float p2)
{
    float inverse = 1.0 -t;
    return 3.0 * inverse * inverse * t * p1 + 3.0 * inverse * t * t * p2 + t * t * t;
}

static float bezier_progress(float progress, CengUICubicBezier curve)
{
    if (progress <= 0.0){
        return 0.0;
    }

    if (progress >= 1.0){
        return 1.0;
    }

    double low = 0.0;
    double high = 1.0;

    for (int i = 0; i < 20; ++i){
        float middle = (low + high) * 0.5; 

        if (cubic_bezier(middle, curve.x1, curve.x2) < progress){
            low = middle;
        }else {
            high = middle;
        }
    }
    return cubic_bezier((low + high) * 0.5f, curve.y1, curve.y2);
}

void ceng_ui_init(CengUI *ui)
{
    *ui = (CengUI){0};
    ui->hovered_button = -1;
    ui->pressed_button = -1;
}

void ceng_ui_resize(CengUI *ui, float width, float height)
{
    ui->width = width;
    ui->height = height;
    update_hover(ui);
}

bool ceng_ui_add_button(CengUI *ui, CengUIButton button)
{
    if (ui->button_count >= CENG_UI_MAX_BUTTONS || !button.label){
        return false;
    }

    ui->button_rows[ui->button_count] = ui->button_count + ui->label_count;

    button.current_background = button.background;
    button.transition_from_background = button.background;
    button.transition_target_background = button.background;
    button.transition_elapsed = button.background_transition_seconds;

    ui->buttons[ui->button_count++] = button;
    return true;
}

bool ceng_ui_add_label(CengUI *ui, CengUILabel label)
{
    if (ui->label_count >= CENG_UI_MAX_LABELS || !label.text){
        return false;
    }

    ui->label_rows[ui->label_count] = ui->button_count + ui->label_count;

    ui->labels[ui->label_count++] = label;
    return true;
}

void ceng_ui_handle_event(CengUI *ui, const CengUIEvent *event)
{
    if (event->type == CENG_UI_POINTER_LEAVE){
        ui->hovered_button = -1;
        ui->pressed_button = -1;
        ui->pointer_inside = false;
        return;
    }

    ui->pointer_x = event->x;
    ui->pointer_y = event->y;
    ui->pointer_inside = true;

    update_hover(ui);
    int hovered = ui->hovered_button;

    ui->hovered_button = hovered;

    if (event->type == CENG_UI_POINTER_DOWN){
        ui->pressed_button = hovered;
    }else if (event->type == CENG_UI_POINTER_UP){
        int pressed = ui->pressed_button;
        ui->pressed_button = -1;

        if (pressed >= 0 &&
            pressed == hovered &&
            (size_t)pressed < ui->button_count){

            CengUIButton *button = &ui->buttons[pressed];

            if (button->on_click){
                button->on_click(button->user_data);
            }
        }
    }
}

void ceng_ui_update(CengUI *ui, float delta_seconds)
{
    if (!(delta_seconds >= 0.0f)){
        delta_seconds = 0.0f;
    }

    for (size_t i = 0; i < ui->button_count; ++i){
        CengUIButton *button = &ui->buttons[i];
        CengUIColor target = button->background;

        if (ui->hovered_button == (int)i){
            if (ui->pressed_button == (int)i && button->has_pressed_style){
                target = button->pressed_background;
            }else if (button->has_hover_style){
                target = button->hover_background;
            }
        }

        if (!same_color(target, button->transition_target_background)){
            button->transition_from_background = button->current_background;
            button->transition_target_background = target;
            button->transition_elapsed = 0.0f;
        }

        float duration = button->background_transition_seconds;

        if (duration <= 0.0f){
            button->current_background = target;
            continue;
        }

        button->transition_elapsed += delta_seconds;

        double progress = (double)button->transition_elapsed / duration;
        if (progress > 1.0f){
            progress = 1.0f;
        }

        if (button->background_transition_easing == CENG_UI_EASING_EASE){
            CengUICubicBezier ease = {0.25f, 0.1f, 0.25f, 1.0f};
            progress = bezier_progress(progress, ease);
        } else if (button->background_transition_easing == CENG_UI_EASING_EASE_IN){
            CengUICubicBezier ease_in = {0.42f, 0.0f, 1.0f, 1.0f};
            progress = bezier_progress(progress, ease_in);
        } else if (button->background_transition_easing == CENG_UI_EASING_EASE_OUT){
            CengUICubicBezier ease_out = {0.0f, 0.0f, 0.58f, 1.0f};
            progress = bezier_progress(progress, ease_out);
        } else if (button->background_transition_easing == CENG_UI_EASING_EASE_IN_OUT){
            CengUICubicBezier ease_in_out = {0.42f, 0.0f, 0.58f, 1.0f};
            progress = bezier_progress(progress, ease_in_out);
        } else if (button->background_transition_easing == CENG_UI_EASING_CUBIC_BEZIER){
            progress = bezier_progress(
                progress,
                button->background_transition_bezier
            );
        }

        button->current_background = interpolate_color(
            button->transition_from_background,
            button->transition_target_background,
            progress
        );
    }
}

size_t ceng_ui_build_draw_commands(
    const CengUI *ui,
    CengUIDrawCommand *commands,
    size_t capacity
){
    size_t required = ui->button_count * 2 + ui->label_count;

    if (!commands || capacity < required){
        return required;
    }

    for (size_t i = 0; i < ui->button_count; i++){
        const CengUIButton *button = &ui->buttons[i];
        CengUIRect rect = button_rect(ui, i);

        CengUIColor background = button->current_background;
        CengUIColor foreground = button->foreground;

        if (ui->hovered_button == (int)i){
            if (button->has_hover_style){
                foreground = button->hover_foreground;
            }

            if (ui->pressed_button == (int)i && button->has_pressed_style){
                foreground = button->pressed_foreground;
            }
        }

        commands[i * 2] = (CengUIDrawCommand){
            .type = CENG_UI_DRAW_RECT,
            .rect = rect,
            .color = background
        };

        commands[i * 2 + 1] = (CengUIDrawCommand){
            .type = CENG_UI_DRAW_TEXT,
            .rect = {
                .x = rect.x + 12.0f,
                .y = rect.y + 16.0f
            },
            .color = foreground,
            .text = button->label
        };
    }
    for (size_t i = 0; i < ui->label_count; ++i){
        const CengUILabel *label = &ui->labels[i];

        commands[ui->button_count * 2 + i] = (CengUIDrawCommand){
            .type = CENG_UI_DRAW_TEXT,
            .rect = {
                .x = 32.0f,
                .y = 36.0f + (float)ui->label_rows[i] * 48.0f
            },
            .color = label->color,
            .text = label->text
        };
    }

    return required;
}