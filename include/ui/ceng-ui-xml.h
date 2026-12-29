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
    CENG_UI_ELEMENT_BUTTON,
    CENG_UI_ELEMENT_LABEL
} CengUIElementType;

typedef struct 
{
    CengUIElementType type;

    //index of the parent element, -1 means the root

    int parent;

    char id[CENG_UI_XML_MAX_ID];
    char text[CENG_UI_XML_MAX_TEXT];
    size_t text_length;
} CengUIElement;

typedef struct
{
    CengUIElement elements[CENG_UI_XML_MAX_ELEMENTS];
    size_t count;
} CengUIDocument;

typedef struct
{
    char message[256];
    unsigned long line;
} CengUIXMLError;

bool ceng_ui_xml_load(
    const char *path,
    CengUIDocument *document,
    CengUIXMLError *error
);

#ifdef __cplusplus
}
#endif

#endif