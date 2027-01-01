#include "ceng-ui-project.h"
#include "ceng-ui-style.h"

#include <stdio.h>
// Loads the Cypher Engine project files
bool ceng_ui_project_load(
    CengUIProject *project,
    const char *xml_path,
    const char *style_path,
    CengUIClickResolver resolve_click,
    void *user_data
){
    //project syntax checkers

    if (!project || !xml_path || !style_path){
        fprintf(stderr, "Invalid UI project arguments\n");
        return false;
    }

    ceng_ui_init(&project->ui);

    CengUIXMLError xml_error;

    if (!ceng_ui_xml_load(xml_path, &project->document, &xml_error)){
        fprintf(stderr, "UI XML error at line %lu: %s\n", xml_error.line, xml_error.message);
        return false;
    }

    CengUIStylesheet stylesheet;
    CengUIStyleError style_error;

    if (!ceng_ui_style_load(style_path, &stylesheet, &style_error)){
        fprintf(stderr, "UI style error at line %lu: %s\n", style_error.line, style_error.message);
        return false;
    }
    //--------

    for (size_t i = 0; i < project->document.count; ++i){
        CengUIElement *element = &project->document.elements[i];

        if (element->type == CENG_UI_ELEMENT_LABEL){
            CengUILabel label = {
                .text = element->text,
                .color = {255, 255, 255, 255}
            };

            ceng_ui_style_label(&stylesheet, element->id, &label);

            if (!ceng_ui_add_label(&project->ui, label)){
                fprintf(stderr, "Cannot add label\n");
                return false;
            }

            continue;
        }

        if (element->type != CENG_UI_ELEMENT_BUTTON){
            continue;
        }

        CengUIButton button = {
            .label = element->text,
            .background = {100, 185, 72, 255},
            .foreground = {255, 255, 255, 255},
            .on_click = resolve_click
                ? resolve_click(element->id, user_data)
                : NULL,
            .user_data = user_data
        };

        ceng_ui_style_button(&stylesheet, element->id, &button);

        if (!ceng_ui_add_button(&project->ui, button)){
            fprintf(stderr, "Cennot add button: %s\n", element->id);
            return false;
        }
    }

    return true;
}