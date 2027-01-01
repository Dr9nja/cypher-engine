#ifndef CENG_UI_PROJECT_H
#define CENG_UI_PROJECT_H

#include "ceng-ui.h"
#include "ceng-ui-xml.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    CengUIDocument document;
    CengUI ui;
} CengUIProject;

typedef CengUIClickHandler (*CengUIClickResolver)(
    const char *id,
    void *user_data
);

bool ceng_ui_project_load(
    CengUIProject *project,
    const char *xml_path,
    const char *style_path,
    CengUIClickResolver resolve_click,
    void *user_data
);

#ifdef __cplusplus
}
#endif

#endif