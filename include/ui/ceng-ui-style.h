#ifndef CENG_UI_STYLE_H
#define CENG_UI_STYLE_H

#include "ceng-ui.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CENG_UI_MAX_STYLE_RULES 128
#define CENG_UI_MAX_SELECTOR 256

typedef struct 
{
    char selector[CENG_UI_MAX_SELECTOR];
    CengUIColor background;
    CengUIColor foreground;

    float background_transition_seconds;
    CengUIEasing background_transition_easing;

    bool has_background;
    bool has_background_transition;

    bool has_foreground;

} CengUIStyleRule;

typedef struct
{
    CengUIStyleRule rules[CENG_UI_MAX_STYLE_RULES];
    size_t count;
} CengUIStylesheet;

typedef struct
{
    char message[256];
    unsigned long line;
} CengUIStyleError;

bool ceng_ui_style_load(
    const char *path,
    CengUIStylesheet *stylesheet,
    CengUIStyleError *error
);

void ceng_ui_style_button(
    const CengUIStylesheet *stylesheet,
    const char *id,
    CengUIButton *button
);

void ceng_ui_style_label(
    const CengUIStylesheet *stylesheet,
    const char *id,
    CengUILabel *label
){
    for (size_t i = 0; i < stylesheet->count; ++i){
        const CengUIStyleRule *rule = &stylesheet->rules[i];

        if (strcmp(rule->selector, "label") == 0 && rule->has_foreground){
            label->color = rule->foreground;
        }
    }

    if (!id || !id[0]){
        return;
    }

    for (size_t i = 0; i < stylesheet->count; ++i){
        const CengUIStyleRule *rule = &stylesheet->rules[i];

        if (rule->selector[0] == '#' &&
            strcmp(rule->selector + 1, id) == 0 &&
            rule->has_foreground){
            label->color = rule->foreground;
        }
    }
}

#ifdef __cplusplus
}
#endif

#endif
