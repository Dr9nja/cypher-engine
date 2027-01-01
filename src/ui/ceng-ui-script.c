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

    if (!script){
        fprintf(stderr, "Cannot allocate script\n");
        return NULL;
    }

    script->state = luaL_newstate();

    if (!script->state){
        fprintf(stderr, "Cannot create Lua state\n");
        free(script);
        return NULL;
    }
}
