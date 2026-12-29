#include "ceng-ui-style.h";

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

    if (ceng_ui_style_load(argv[2], &stylesheet, &error) ||
        error.line != 1 || strcmp(error.message, "Unsupported selector: label") != 0) {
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