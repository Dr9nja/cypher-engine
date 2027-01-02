#include "ceng-ui-script.h"

#include <stdio.h>
#include <string.h>

static void on_settings(void *user_data)
{
    ++*(int *)user_data;
}

static CengUIClickHandler resolve_click(const char *id, void *user_data)
{
    (void)user_data;
    return strcmp(id, "settings") == 0 ? on_settings : NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 2 && argc != 5){
        fprintf(stderr, "Usage: lua-script-test <script.lua> [<ui.xml> <ui.css> <assert.lua>]\n");
        return 1;
    }

    CengUIScript *script = ceng_ui_script_create();

    if (!script){
        return 1;
    }

    bool loaded = ceng_ui_script_load(script, argv[1]);
    if (loaded && argc == 5){
        CengUIProject project;
        int settings_clicks = 0;
        loaded = ceng_ui_project_load(
            &project, argv[2], argv[3], resolve_click, &settings_clicks
        ) && ceng_ui_script_bind(script, &project);

        if (loaded){
            ceng_ui_resize(&project.ui, 640.0f, 480.0f);
            CengUIEvent event = {
                .type = CENG_UI_POINTER_DOWN,
                .x = 30.0f,
                .y = 75.0f
            };
            ceng_ui_handle_event(&project.ui, &event);
            event.type = CENG_UI_POINTER_UP;
            ceng_ui_handle_event(&project.ui, &event);

            event.y = 125.0f;
            event.type = CENG_UI_POINTER_DOWN;
            ceng_ui_handle_event(&project.ui, &event);
            event.type = CENG_UI_POINTER_UP;
            ceng_ui_handle_event(&project.ui, &event);

            if (settings_clicks != 1){
                fprintf(stderr, "Unbound button did not retain its callback\n");
                loaded = false;
            } else {
                loaded = ceng_ui_script_load(script, argv[4]);
            }
        }
    }
    ceng_ui_script_destroy(script);

    return loaded ? 0 : 1;
}