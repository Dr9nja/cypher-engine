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
}