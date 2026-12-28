#include "ceng-ui-xml.h"

#include <expat.h>

#include <stdio.h>
#include <string.h>

#define MAX_XML_BYTES 65536 //64 KiB of data

typedef struct 
{
    XML_Parser parser;
    CengUIDocument document;
    CengUIXMLError *error;
    int current;
    bool failed;
} ParserState;

static bool is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static void fail(ParserState *state, const char *message)
{
    if (state->failed){
        return;
    }
    
    state->failed = true;

    snprintf(
        state->error->message,
        sizeof(state->error->message),
        "%s", message
    );

    state->error->message = (unsigned long)XML_GetCurrentLineNumber(state->parser);

    XML_StopParser(state->parser, XML_FALSE);
}

static void XMLCALL start_element(
    void *user_data,
    const XML_Char *name,
    const XML_Char **attributes
){
    ParserState *state = user_data;
    CengUIElementType type;

    if (strcmp(name, "view") == 0){
        type = CENG_UI_ELEMENT_VIEW;
    }else if (strcmp(name, "button") == 0){
        type = CENG_UI_ELEMENT_BUTTON;
    }else{
        fail(state, "Unsupported element");
        return;
    }

    if (state->current == -1){
        if (state->document.count != 0 || type != CENG_UI_ELEMENT_VIEW){
            fail(state, "The root element must be a view.");
            return;
        }
    }else if (
        state->document.elements[state->current].type != CENG_UI_ELEMENT_VIEW
    ){
        fail(state, "Only views can contain elements");
        return;
    }

    if (state->document.count >= CENG_UI_XML_MAX_ELEMENTS){
        fail(state, "Too many UI elements");
        return;
    }

}

