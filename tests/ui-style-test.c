#include "ceng-ui-style.h"

#include <stdio.h>
#include <string.h>

static bool color_is(CengUIColor color, unsigned char r, unsigned char g, unsigned char b)
{
    return color.r == r && color.g == g && color.b == b && color.a == 255;
}

int main(int argc, char *argv[])
{
    if (argc != 4){
        fprintf(stderr, "Usage: %s <valid.css> <invalid-selector.css> <invalid-property.css>\n", argv[0]);
        return 1;
    }

    CengUIStylesheet stylesheet;
    CengUIStyleError error;
    if (!ceng_ui_style_load(argv[1], &stylesheet, &error)){
        fprintf(stderr, "Valid stylesheet rejected: %s\n", error.message);
        return 1;
    }

    CengUIButton button = {0};
    ceng_ui_style_button(&stylesheet, "settings", &button);
    //decimals
    if (!color_is(button.background, 0x12, 0x34, 0x56) ||
        !color_is(button.foreground, 0xaa, 0xbb, 0xcc)) {
        fprintf(stderr, "Style precedence or colors are incorrect\n");
        return 1;
    }
    button = (CengUIButton){0};
    ceng_ui_style_button(&stylesheet, "other", &button);
    if (!color_is(button.background, 0xab, 0xcd, 0xef)) {
        fprintf(stderr, "General button style was not applied\n");
        return 1;
    }
    if (!button.has_pressed_style ||
        !color_is(button.pressed_background, 0x77, 0x88, 0x99) ||
        !color_is(button.pressed_foreground, 0x44, 0x55, 0x66)) {
        fprintf(stderr, "Active and pressed styles were not combined in order\n");
        return 1;
    }

    if (button.background_transition_seconds < 0.299f ||
        button.background_transition_seconds > 0.301f ||
        button.background_transition_easing != CENG_UI_EASING_EASE) {
        fprintf(stderr, "Button transition was not applied\n");
        return 1;
    }

    CengUILabel label = {0};
    ceng_ui_style_label(&stylesheet, "other", &label);
    if (!color_is(label.color, 0xab, 0xcd, 0xef)) {
        fprintf(stderr, "General label color was not applied\n");
        return 1;
    }

    ceng_ui_style_label(&stylesheet, "title", &label);
    if (!color_is(label.color, 0x12, 0x34, 0x56)) {
        fprintf(stderr, "Label ID color did not override general color\n");
        return 1;
    }

    CengUI ui;
    ceng_ui_init(&ui);
    ceng_ui_resize(&ui, 640.0f, 480.0f);

    CengUIButton animated = {
        .label = "Animated",
        .background = {0, 0, 0, 255},
        .hover_background = {200, 200, 200, 255},
        .has_hover_style = true,
        .background_transition_seconds = 0.4f,
        .background_transition_easing = CENG_UI_EASING_LINEAR
    };

    if (!ceng_ui_add_button(&ui, animated)) {
        fprintf(stderr, "Could not add animated button\n");
        return 1;
    }

    CengUIEvent event = {
        .type = CENG_UI_POINTER_MOVE,
        .x = 30.0f,
        .y = 30.0f
    };
    ceng_ui_handle_event(&ui, &event);
    ceng_ui_update(&ui, 0.2f);

    if (!color_is(ui.buttons[0].current_background, 100, 100, 100)) {
        fprintf(stderr, "Hover transition did not reach its midpoint\n");
        return 1;
    }

    event.type = CENG_UI_POINTER_LEAVE;
    ceng_ui_handle_event(&ui, &event);
    ceng_ui_update(&ui, 0.2f);

    if (!color_is(ui.buttons[0].current_background, 50, 50, 50)) {
        fprintf(stderr, "Hover transition did not reverse\n");
        return 1;
    }

    if (ceng_ui_style_load(argv[2], &stylesheet, &error) ||
        error.line != 1 || strcmp(error.message, "Unsupported selector: unknown") != 0) {
        fprintf(stderr, "Invalid selector error is incorrect: %s\n", error.message);
        return 1;
    }
    if (ceng_ui_style_load(argv[3], &stylesheet, &error) ||
        error.line != 2 || strcmp(error.message, "Unsupported property: border") != 0) {
        fprintf(stderr, "Invalid property error is incorrect: %s\n", error.message);
        return 1;
    }

    return 0;
}