#ifndef CENG_UI_H
#define CENG_UI_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CENG_UI_MAX_BUTTONS 8
#define CENG_UI_MAX_LABELS 8

//==========================================
//==================ENUMS===================
//==========================================

// UI easing
typedef enum {
    CENG_UI_EASING_LINEAR,
    CENG_UI_EASING_EASE,
    CENG_UI_EASING_EASE_IN,
    CENG_UI_EASING_EASE_OUT,
    CENG_UI_EASING_EASE_IN_OUT,
    
    CENG_UI_EASING_CUBIC_BEZIER
} CengUIEasing;

// UI event types
typedef enum 
{
    CENG_UI_POINTER_MOVE,
    CENG_UI_POINTER_DOWN,
    CENG_UI_POINTER_UP,
    CENG_UI_POINTER_LEAVE
} CengUIEventType;

// UI draw types
typedef enum
{
    CENG_UI_DRAW_RECT,
    CENG_UI_DRAW_TEXT
} CengUIDrawType;
//==========================================

//==========================================
//================SUB-STRUCTS===============
//==========================================

// UI Color
typedef struct 
{
    unsigned char r, g, b, a;
} CengUIColor;

// UI Core Framer
typedef struct 
{
    float x, y, width, height;
} CengUIRect;

// UI Label
typedef struct
{
    const char *text;
    CengUIColor color;
} CengUILabel;

// UI Event Handler
typedef struct {
    CengUIEventType type;
    float x;
    float y;
} CengUIEvent;

// UI Drawing Commander
typedef struct 
{
    CengUIDrawType type;
    CengUIRect rect;
    CengUIColor color;
    const char *text;
} CengUIDrawCommand;

// UI Bézier Easing
typedef struct
{
    float x1, y1;
    float x2, y2;
} CengUICubicBezier;

//==========================================

//==========================================
//===================CORE===================
//==========================================

// UI click handler
typedef void (*CengUIClickHandler)(void *user_data);

// UI Button
typedef struct 
{
    //core attributes
    const char *label;
    CengUIColor background;
    CengUIColor foreground;
    CengUIClickHandler on_click;

    //hover color handler
    CengUIColor hover_background;
    CengUIColor hover_foreground;
    CengUIColor pressed_background;
    CengUIColor pressed_foreground;

    //style button color transform
    float background_transition_seconds;
    CengUIEasing background_transition_easing;
    CengUICubicBezier background_transition_bezier;

    CengUIColor current_background;
    CengUIColor transition_from_background;
    CengUIColor transition_target_background;
    float transition_elapsed;

    //user
    void *user_data;
    
    //states
    bool has_hover_style;
    bool has_pressed_style;
} CengUIButton;

// UI Core
typedef struct
{
    CengUIButton buttons[CENG_UI_MAX_BUTTONS];
    size_t button_count;

    CengUILabel labels[CENG_UI_MAX_LABELS];
    size_t label_count;

    size_t button_rows[CENG_UI_MAX_BUTTONS];
    size_t label_rows[CENG_UI_MAX_LABELS];

    float pointer_x;
    float pointer_y;

    float width;
    float height;

    int pressed_button;
    int hovered_button;

    bool pointer_inside;
} CengUI;
//==========================================

//==========================================
//=================LOGIC====================
//==========================================

void ceng_ui_init(CengUI *ui);

void ceng_ui_update(CengUI *ui, float delta_seconds);
void ceng_ui_resize(CengUI *ui, float width, float height);

bool ceng_ui_add_button(CengUI *ui, CengUIButton button);
bool ceng_ui_add_label(CengUI *ui, CengUILabel label);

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