#include "ceng-ui-project.h"
#include "ceng-ui-style.h"

#include <stdio.h>

bool ceng_ui_ptoject_load(
    CengUIProject *project,
    const char *xml_path,
    const char *style_path,
    CengUIClickResolver resolve_click,
    void *user_data
){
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
}