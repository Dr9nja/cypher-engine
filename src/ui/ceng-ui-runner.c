#include "ceng-ui-project.h"
#include "ceng-sdl3-ui.h"
#include "ceng-ui-script.h"

#include <SDL3/SDL_main.h>
#include <stdio.h>

int main(int argc, char *argv[])
{
    if (argc != 4){
        fprintf(stderr, "Usage: ceng-ui-runner <xml> <css> <main.lua>\n");
        return 1;
    }

    CengUIProject project;

    if (!ceng_ui_project_load(&project, argv[1], argv[2], NULL, NULL)){
        return 1;
    }

    CengUIScript *script = ceng_ui_script_create();

    if (!script){
        return 1;
    }
}