#ifndef CENG_UI_H
#define CENG_UI_H

#include <stdbool.h>
#include <stddef.h>

#ifdef _cplusplus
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
    void *user_data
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



}