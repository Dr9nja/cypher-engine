#include "ceng-ui-style.h"

#include <ctype.h>
#include <string.h>
#include <stdio.h>

static char *trim(char *text)
{
    while (isspace((unsigned char)*text)) {
        ++text;
    }

    char *end = text + strlen(text);

    while (end > text && isspace((unsigned char)end[-1])){
        --end;
    }

    *end = '\0';
    return text;
}
static int hex_digit(char c)
{
    //converting a hexadecimal character into an integer :P
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}