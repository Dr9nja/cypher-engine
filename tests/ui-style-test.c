#include "ceng-ui-style.h";

#include <stdio.h>
#include <string.h>

static bool color_is(CengUIColor color, unsigned char r, unsigned char g, unsigned char b)
{
    return color.r == r && color.g == g && color.b == b && color.a == 255;
}

