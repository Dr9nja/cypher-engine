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
