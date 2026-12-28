#include "ceng-ui-xml.h"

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

    if (document.count != 3 ||
        document.elements[0].type != CENG_UI_ELEMENT_VIEW ||
        document.elements[1].parent != 0 ||
        document.elements[2].parent != 0 ||
        strcmp(document.elements[1].id, "new-project") != 0 ||
        strcmp(document.elements[1].text, "New Project") != 0 ||
        strcmp(document.elements[2].text, "Settings") != 0) {
        fprintf(stderr, "Unexpected element tree or text\n");
        return 1;
    }

    if (ceng_ui_xml_load(argv[2], &document, &error) ||
        strcmp(error.message, "Button text cannot be empty.") != 0 ||
        error.line == 0){
        fprintf(stderr, "Whitespace-only button was not rejected\n");
        return 1;
    }

    return 0;
}