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


