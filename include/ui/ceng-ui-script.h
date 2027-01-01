#ifndef CENG_UI_SCRIPT_H
#define CENG_UI_SCRIPT_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// CyScript 
typedef struct CengUIScript CengUIScript;

CengUIScript *ceng_ui_script_create(void);
bool ceng_ui_script_load(CengUIScript *script, const char *path);
void ceng_ui_script_destroy(CengUIScript *script);

#ifdef __cplusplus
}
#endif

#endif