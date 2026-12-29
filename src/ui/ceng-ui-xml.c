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

    state->error->line = (unsigned long)XML_GetCurrentLineNumber(state->parser);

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
    } else if (strcmp(name, "label") == 0) {
    type = CENG_UI_ELEMENT_LABEL;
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

    const char *id = NULL;

    for (size_t i = 0; attributes[i] != NULL; i += 2){
        if (strcmp(attributes[i], "id") != 0){
            fail(state, "Unsupported attribute");
            return;
        }
        id = attributes[i + 1];
    }

    if (type == CENG_UI_ELEMENT_BUTTON && (!id || !id[0])){
        fail(state, "Every button should have an id");
        return;
    }

    if (id){
        if (strlen(id) >= CENG_UI_XML_MAX_ID){
            fail(state, "Element id is too long");
            return;
        }
        for (size_t i = 0; i < state->document.count; ++i){
            if (strcmp(state->document.elements[i].id, id) == 0){
                fail(state, "Dublicate element id");
                return;
            }
        }
    }

    size_t index = state->document.count++;
    CengUIElement *element = &state->document.elements[index];

    element->type = type;
    element->parent = state->current;

    if (id){
        strcpy(element->id, id);
    }

    state->current = (int)index;
}

static void XMLCALL text_data(
    void *user_data,
    const XML_Char *text,
    int length
){
    ParserState *state = user_data;

    if (state->current < 0){
        return;
    }

    CengUIElement *element = &state->document.elements[state->current];

    if (element->type == CENG_UI_ELEMENT_VIEW){
        for (int i = 0; i < length; ++i){
            if (!is_space(text[i])){
                fail(state, "A view cannot contain text directly.");
                return;
            }
        }
        return;
    }

    size_t added = (size_t)length;

    if (added >= CENG_UI_XML_MAX_TEXT - element->text_length){
        fail(state, "Button text is too long.");
        return;
    }

    memcpy(element->text + element->text_length, text, added);
    element->text_length += added;
    element->text[element->text_length] = '\0';
}

static void XMLCALL end_element(
    void *user_data,
    const XML_Char *name
){
    (void)name;

    ParserState *state = user_data;

    if (state->current < 0){
        fail(state, "Unexpected closing element.");
        return;
    }

    CengUIElement *element = &state->document.elements[state->current];
    
    if (element->type == CENG_UI_ELEMENT_BUTTON ||
        element->type == CENG_UI_ELEMENT_LABEL){
        size_t start = 0;
        size_t end = element->text_length;

        while (start < end && is_space(element->text[start])){
            ++start;
        }
        while (end > start && is_space(element->text[end - 1])){
            --end;
        }

        size_t length = end - start;

        if (length == 0){
            fail(state, "Element text cannot be empty.");
            return;
        }

        memmove(element->text, element->text + start, length);
        element->text[length] = '\0';
        element->text_length = length;
    }
    state->current = element->parent;
}

static void XMLCALL reject_doctype(
    void *user_data,
    const XML_Char *name,
    const XML_Char *system_id,
    const XML_Char *public_id,
    int has_internal_subset
){
    (void)name;
    (void)system_id;
    (void)public_id;
    (void)has_internal_subset;

    fail(user_data, "DOCTYPE is not supported.");
}

bool ceng_ui_xml_load(
    const char *path,
    CengUIDocument *document,
    CengUIXMLError *error
){
    if (!path || !document || !error){
        return false;
    }

    *error = (CengUIXMLError){0};

    FILE *file = fopen(path, "rb");

    if (!file){
        snprintf(error->message, sizeof(error->message),
                    "Cannot open XML file: %s", path);
        return false;
    }
    char buffer[MAX_XML_BYTES + 1];
    size_t lenght = fread(buffer, 1, sizeof(buffer), file);
    bool read_failed = ferror(file) != 0;

    fclose(file);

    if (read_failed){
        snprintf(error->message, sizeof(error->message),
                    "Cannot read XML file");
        return false;
    }

    if (lenght > MAX_XML_BYTES){
        snprintf(error->message, sizeof(error->message),
                    "XML file is too large");
        return false;
    }

    XML_Parser parser = XML_ParserCreate(NULL);

    if (!parser){
        snprintf(error->message, sizeof(error->message),
                    "Cannot create XML parser");
        return false;
    }

    ParserState state = {
        .parser = parser,
        .error = error,
        .current = -1
    };

    XML_SetUserData(parser, &state);
    XML_SetElementHandler(parser, start_element, end_element);
    XML_SetCharacterDataHandler(parser, text_data);
    XML_SetStartDoctypeDeclHandler(parser, reject_doctype);

    enum XML_Status status = XML_Parse(parser, buffer, (int)lenght, XML_TRUE);

    if (status == XML_STATUS_ERROR && !state.failed){
        error->line = (unsigned long)XML_GetCurrentLineNumber(parser);

        snprintf(
            error->message,
            sizeof(error->message),
            "XML Error: %s",
            XML_ErrorString(XML_GetErrorCode(parser))
        );
    }

    if (status == XML_STATUS_OK && state.document.count == 0){
        snprintf(error->message, sizeof(error->message),
                    "The document is empty");
        status = XML_STATUS_ERROR;
    }

    XML_ParserFree(parser);

    if (status != XML_STATUS_OK){
        return false;
    }
    
    *document = state.document;
    return true;
}

