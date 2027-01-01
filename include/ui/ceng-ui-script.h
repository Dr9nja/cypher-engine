#ifndef CENG_UI_SCRIPT_H
#define CENG_UI_SCRIPT_H

#include <stdbool.h>

#include "ceng-ui-project.h"

#ifdef __cplusplus
extern "C" {
#endif

// CyScript 
typedef struct CengUIScript CengUIScript;

CengUIScript *ceng_ui_script_create(void);

bool ceng_ui_script_load(CengUIScript *script, const char *path);
bool ceng_ui_script_bind(CengUIScript *script, CengUIProject *project);

void ceng_ui_script_destroy(CengUIScript *script);

#ifdef __cplusplus
}
#endif

#endif