#include "ceng-ui-script.h"

#include <stdio.h>

int main(int argc, char *argv[])
{
    if (argc != 2){
        fprintf(stderr, "Usage: lua-script-test <script.lua>\n");
        return 1;
    }

    CengUIScript *script = ceng_ui_script_create();

    if (!script){
        return 1;
    }

    bool loaded = ceng_ui_script_load(script, argv[1]);
    ceng_ui_script_destroy(script);

    return loaded ? 0 : 1;
}