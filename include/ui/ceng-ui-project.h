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

#ifdef __cplusplus
}
#endif

#endif