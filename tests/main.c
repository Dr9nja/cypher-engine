#include "ceng-ui.h"
#include "ceng-ui-xml.h"
#include "ceng-ui-style.h"
#include "ceng-sdl3-ui.h"

#include <SDL3/SDL_main.h>

#include <stdio.h>
#include <string.h>

static void new_project(void *user_data)
{
    (void)user_data;
    puts("Play clicked");
}

int main(int argc, char *argv[])
{
    const char *path = argc > 1 ? argv[1] : "tests/ui.xml";
    CengUIDocument document;
    CengUIXMLError error;

    if (!ceng_ui_xml_load(path, &document, &error)){
        fprintf(stderr, "UI XML error at line %lu: %s\n",
                error.line, error.message);
        return 1;
    }

    const char *style_path = argc > 2 ? argv[2] : "tests/ui.css";
    CengUIStylesheet stylesheet;
    CengUIStyleError style_error;

    if (!ceng_ui_style_load(style_path, &stylesheet, &style_error)){
        fprintf(stderr, "UI style error at line %lu: %s\n",
                style_error.line, style_error.message);
        return 1;
    }

    CengUI ui;
    ceng_ui_init(&ui);

    for (size_t i = 0; i < document.count; ++i){
        CengUIElement *element = &document.elements[i];

        if (element->type == CENG_UI_ELEMENT_LABEL){
            CengUILabel label = {
                .text = element->text,
                .color = {255, 255, 255, 255}
            };

            ceng_ui_style_label(&stylesheet, element->id, &label);

            if (!ceng_ui_add_label(&ui, label)){
                fprintf(stderr, "Cannot add label\n");
                return 1;
            }

            continue;
        }

        if (element->type != CENG_UI_ELEMENT_BUTTON){
            continue;
        }

        CengUIButton button = {
            .label = element->text,
            .background = {98, 70, 234, 255},
            .foreground = {255, 255, 255, 255},
            .on_click = strcmp(element->id, "new-project") == 0
                ? new_project
                : NULL,
            .user_data = NULL
        };

        ceng_ui_style_button(&stylesheet, element->id, &button);

        if (!ceng_ui_add_button(&ui, button)){
            fprintf(stderr, "Cannot add button: %s\n", element->id);
            return 1;
        }
    }

    return ceng_sdl3_ui_run(&ui, "Test UI", 640, 480);
}