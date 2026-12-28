#ifndef CENG_UI_XML_H
#define CENG_UI_XML_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CENG_UI_XML_MAX_ELEMENTS 32
#define CENG_UI_XML_MAX_ID 64
#define CENG_UI_XML_MAX_TEXT 256

typedef enum {
    CENG_UI_ELEMENT_VIEW,
    CENG_UI_ELEMENT_BUTTON
} CengUIElementType;

typedef struct 
{
    CengUIElementType type;

    //index of the parent element, -1 means the root

    int parent;

    char id[CENG_UI_XML_MAX_ID];
    char text[CENG_UI_XML_MAX_TEXT];
    size_t text_lenght;
} CengUIElement


#endif
}
