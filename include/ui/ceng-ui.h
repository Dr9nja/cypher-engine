#ifndef CENG_UI_H
#define CENG_UI_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CENG_UI_MAX_BUTTONS 8

typedef struct 
{
    unsigned char r, g, b, a;
} CengUIColor;

typedef struct 
{
    float x, y, width, height;
} CengUIRect;

typedef void (*CengUIClickHandler)(void *user_data);

typedef struct 
{
    const char *label;
    CengUIColor background;
    CengUIColor foreground;
    CengUIClickHandler on_click;
    void *user_data;
} CengUIButton;

typedef struct
{
    CengUIButton buttons[CENG_UI_MAX_BUTTONS];
    size_t button_count;

    float width;
    float height;

    int pressed_button;
} CengUI;

typedef enum 
{
    CENG_UI_POINTER_DOWN,
    CENG_UI_POINTER_UP
} CengUIEventType;

typedef struct {
    CengUIEventType type;
    float x;
    float y;
} CengUIEvent;

typedef enum
{
    CENG_UI_DRAW_RECT,
    CENG_UI_DRAW_TEXT
} CengUIDrawType;

typedef struct 
{
    CengUIDrawType type;
    CengUIRect rect;
    CengUIColor color;
    const char *text;
} CengUIDrawCommand;

void ceng_ui_init(CengUI *ui);
void ceng_ui_resize(CengUI *ui, float width, float height);

bool ceng_ui_add_button(CengUI *ui, CengUIButton button);

void ceng_ui_handle_event(CengUI *ui, const CengUIEvent *event);

size_t ceng_ui_build_draw_commands(
    const CengUI *ui,
    CengUIDrawCommand *commands,
    size_t capacity
);

#ifdef __cplusplus
}
#endif

#endif