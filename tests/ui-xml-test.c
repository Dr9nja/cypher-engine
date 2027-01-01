#include "ceng-ui-xml.h"
#include "ceng-ui.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    if (argc != 3){
        fprintf(stderr, "Usage: %s <valid.xml> <invalid.xml>\n", argv[0]);
        return 1;
    }

    CengUIDocument document;
    CengUIXMLError error;
    if (!ceng_ui_xml_load(argv[1], &document, &error)){
        fprintf(stderr, "Valid XML rejected: %s\n", error.message);
        return 1;
    }

    if (document.count != 5 ||
        document.elements[0].type != CENG_UI_ELEMENT_VIEW ||
        document.elements[1].type != CENG_UI_ELEMENT_LABEL ||
        document.elements[2].type != CENG_UI_ELEMENT_BUTTON ||
        document.elements[3].type != CENG_UI_ELEMENT_BUTTON ||
        document.elements[4].type != CENG_UI_ELEMENT_LABEL ||
        document.elements[1].parent != 0 ||
        document.elements[2].parent != 0 ||
        document.elements[3].parent != 0 ||
        document.elements[4].parent != 0 ||
        strcmp(document.elements[1].id, "title") != 0 ||
        strcmp(document.elements[1].text, "My Game") != 0 ||
        strcmp(document.elements[2].id, "new-project") != 0 ||
        strcmp(document.elements[2].text, "Play") != 0 ||
        strcmp(document.elements[3].text, "Settings") != 0 ||
        strcmp(document.elements[4].text, ":P") != 0) {
        fprintf(stderr, "Unexpected element tree or text\n");
        return 1;
    }

    if (ceng_ui_xml_load(argv[2], &document, &error) ||
        strcmp(error.message, "Element text cannot be empty.") != 0 ||
        error.line == 0){
        fprintf(stderr, "Whitespace-only button was not rejected\n");
        return 1;
    }

    CengUI ui;
    ceng_ui_init(&ui);
    ceng_ui_resize(&ui, 640, 480);
    if (!ceng_ui_add_label(&ui, (CengUILabel){.text = "Title"}) ||
        !ceng_ui_add_button(&ui, (CengUIButton){.label = "Play"}) ||
        !ceng_ui_add_label(&ui, (CengUILabel){.text = "Help"})) {
        fprintf(stderr, "Could not add labels and button\n");
        return 1;
    }

    CengUIDrawCommand commands[4] = {0};
    if (ceng_ui_build_draw_commands(&ui, commands, 4) != 4 ||
        commands[0].rect.y != 68.0f ||
        commands[2].type != CENG_UI_DRAW_TEXT ||
        !commands[2].text || strcmp(commands[2].text, "Title") != 0 ||
        commands[2].rect.y != 36.0f ||
        commands[3].type != CENG_UI_DRAW_TEXT ||
        !commands[3].text || strcmp(commands[3].text, "Help") != 0 ||
        commands[3].rect.y != 132.0f) {
        fprintf(stderr, "Label draw commands or row order are incorrect\n");
        return 1;
    }

    return 0;
}