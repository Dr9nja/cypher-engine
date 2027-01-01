#include "ceng-ui-script.h"

#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#include <stdio.h>
#include <stdlib.h>

struct CengUIScript
{
    lua_State *state;
};

CengUIScript *ceng_ui_script_create(void)
{
    CengUIScript *script = malloc(sizeof(*script));

    
}
