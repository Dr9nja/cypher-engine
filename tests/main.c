#include "ceng-ui-project.h"
#include "ceng-sdl3-ui.h"
#include "ceng-ui-script.h"

#include <SDL3/SDL_main.h>

#include <stdio.h>
#include <string.h>

static void new_project(void *user_data)
{
    (void)user_data;
    puts("Play clicked");
}

static CengUIClickHandler resolve_click(const char *id, void *user_data)
{
    (void)user_data;

    if (strcmp(id, "new-project") == 0){
        return new_project;
    }

    return NULL;
}

int main(int argc, char *argv[])
{
    const char *xml_path = argc > 1 ? argv[1] : "tests/ui.xml";
    const char *style_path = argc > 2 ? argv[2] : "tests/ui.css";
    const char *script_path = argc > 3 ? argv[3] : "tests/ui-script-test.lua";

    CengUIProject project;
    if (!ceng_ui_project_load(
            &project, xml_path, style_path, resolve_click, NULL)){
        return 1;
    }

    CengUIScript *script = ceng_ui_script_create();

    if (!script){
        return 1;
    }

    if (!ceng_ui_script_load(script, script_path) ||
        !ceng_ui_script_bind(script, &project)){
        ceng_ui_script_destroy(script);
        return 1;
    }

    int result = ceng_sdl3_ui_run(&project.ui, "Test UI", 640, 480);

    ceng_ui_script_destroy(script);
    return result;
}