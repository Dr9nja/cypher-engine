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

