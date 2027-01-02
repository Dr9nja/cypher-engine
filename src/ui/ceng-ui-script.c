#include "ceng-ui-script.h"

#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CENG_UI_ELEMENT_META "ceng.element"

typedef struct
{
    CengUIScript *script;
    char id[CENG_UI_XML_MAX_ID];
} CengUIScriptBinding;


struct CengUIScript
{
    CengUIProject *project;

    lua_State *state;
    bool bound;
    CengUIScriptBinding bindings[CENG_UI_MAX_BUTTONS];
};

typedef struct 
{
    CengUIScript *script;
    size_t index;
} CengUIElementHandle;

static CengUIElement *check_element(lua_State *state)
{
    CengUIElementHandle *handle = luaL_checkudata(state, 1, CENG_UI_ELEMENT_META);

    return &handle->script->project->document.elements[handle->index];
}

static int element_index(lua_State *state)
{
    CengUIElement *element = check_element(state);
    const char *key = luaL_checkstring(state, 2);

    if (strcmp(key, "id") == 0){
        lua_pushstring(state, element->id);
    } else if (strcmp(key, "text") == 0 && element->type != CENG_UI_ELEMENT_VIEW){
        lua_pushstring(state, element->text);
    } else {
        lua_pushnil(state);
    }
    
    return 1;
}

static int element_newindex(lua_State *state)
{
    CengUIElement *element = check_element(state);
    const char *key = luaL_checkstring(state, 2);

    if (strcmp(key, "text") != 0 || element->type == CENG_UI_ELEMENT_VIEW){
        return luaL_error(state, "cannot see '%s' on this element", key);
    }

    size_t length;
    const char *text = luaL_checklstring(state, 3, &length);

    if (length == 0 || length >= CENG_UI_XML_MAX_TEXT || strlen(text) != length){
        return luaL_error(state, "invalid text length or content");
    }

    memcpy(element->text, text, length + 1);
    element->text_length = length;
    return 0;
}

static int ui_find_by_id(lua_State *state)
{
    CengUIScript *script = lua_touserdata(state, lua_upvalueindex(1));
    const char *id = luaL_checkstring(state, 2);

    if (!script->project){
        return luaL_error(state, "use the UI inside a button handler");
    }

    for (size_t i = 0; i < script->project->document.count; ++i){
        if (id[0] &&
            strcmp(script->project->document.elements[i].id, id) == 0){
            CengUIElementHandle *handle = lua_newuserdatauv(state, sizeof(*handle), 0);

            handle->script = script;
            handle->index = i;
            luaL_setmetatable(state, CENG_UI_ELEMENT_META);
            return 1;
        }
    }

    lua_pushnil(state);
    return 1;
}

//CyScript custom

static void register_ui_api(CengUIScript *script)
{
    lua_State *state = script->state;

    luaL_newmetatable(state, CENG_UI_ELEMENT_META);
    lua_pushcfunction(state, element_index);
    lua_setfield(state, -2, "__index");
    lua_pushcfunction(state, element_newindex);
    lua_setfield(state, -2, "__newindex");
    lua_pushliteral(state, "locked");
    lua_setfield(state, -2, "__metatable");
    lua_pop(state, 1);

    lua_newtable(state);
    lua_pushlightuserdata(state, script);
    lua_pushcclosure(state, ui_find_by_id, 1);
    lua_setfield(state, -2, "FindByID");
    lua_setglobal(state, "ui");
}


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

    script->bound = false;

    lua_State *state = script->state;

    luaL_requiref(state, LUA_GNAME, luaopen_base, 1);
    lua_pop(state, 1);

    luaL_requiref(state, LUA_TABLIBNAME, luaopen_table, 1);
    lua_pop(state, 1);

    luaL_requiref(state, LUA_STRLIBNAME, luaopen_string, 1);
    lua_pop(state, 1);

    luaL_requiref(state, LUA_MATHLIBNAME, luaopen_math, 1);
    lua_pop(state, 1);

    lua_pushnil(state);
    lua_setglobal(state, "dofile");

    lua_pushnil(state);
    lua_setglobal(state, "loadfile");

    script->project = NULL;
    register_ui_api(script);

    return script;
}

bool ceng_ui_script_load(CengUIScript *script, const char *path)
{
    if (!script || !path){
        fprintf(stderr, "Invalid script argumanets\n");
        return false;
    }

    lua_State *state = script->state;

    int status = luaL_loadfilex(state, path, "t");

    if (status == LUA_OK){
        status = lua_pcall(state, 0, 0, 0);
    }

    if (status != LUA_OK){
        const char *message = lua_tostring(state, -1);
        fprintf(stderr, "Lua error: %s\n",
                message ? message : "non-string error");
        lua_pop(state, 1);
        return false;
    }
    return true;
}

static bool push_buttons_table(lua_State *state)
{
    lua_pushglobaltable(state);
    lua_pushliteral(state, "buttons");
    lua_rawget(state, -2);
    lua_remove(state, -2);

    if (!lua_istable(state, -1)){
        fprintf(stderr, "Lua script must define a buttons table\n");
        lua_pop(state, 1);
        return false;
    }

    return true;
}

static void call_lua_button(void *user_data)
{
    CengUIScriptBinding *binding = user_data;
    lua_State *state = binding->script->state;

    if (!push_buttons_table(state)){
        return;
    }

    lua_pushstring(state, binding->id);
    lua_rawget(state, -2);
    lua_remove(state, -2);

    if (!lua_isfunction(state, -1)){
        fprintf(stderr, "Lua handler is not a function: %s\n", binding->id);
        lua_pop(state, 1);
        return;
    }

    if (lua_pcall(state, 0, 0, 0) != LUA_OK){
        const char *message = lua_tostring(state, -1);
        fprintf(stderr, "Lua button error (%s): %s\n", binding->id, message ? message : "non-string error");
        lua_pop(state, 1);
    }
}

bool ceng_ui_script_bind(CengUIScript *script, CengUIProject *project)
{
    if (!script || !project){
        fprintf(stderr, "Invalid script binding argumets\n");
        return false;
    }

    if (script->bound){
        fprintf(stderr, "Script is already bound to a project\n");
        return false;
    }

    if (project->ui.button_count > CENG_UI_MAX_BUTTONS ||
        project->document.count > CENG_UI_XML_MAX_ELEMENTS){
        fprintf(stderr, "Invalid project widget count\n");
        return false;
    }

    lua_State *state = script->state;

    if (!push_buttons_table(state)){
        return false;
    }

    bool has_handler[CENG_UI_MAX_BUTTONS] = {false};
    size_t button_index = 0;

    for (size_t i = 0; i < project->document.count; ++i){
        CengUIElement *element = &project->document.elements[i];

        if (element->type != CENG_UI_ELEMENT_BUTTON){
            continue;
        }

        if (button_index >= project->ui.button_count){
            fprintf(stderr, "Project button count does not match document\n");
            lua_pop(state, 1);
            return false;
        }

        lua_pushstring(state, element->id);
        lua_rawget(state, -2);

        if (!lua_isnil(state, -1) && !lua_isfunction(state, -1)){
            fprintf(stderr, "Lua handler is not a function: %s\n", element->id);
            lua_pop(state, 2);
            return false;
        }

        has_handler[button_index] = lua_isfunction(state, -1);
        lua_pop(state, 1);

        script->bindings[button_index].script = script;
        strcpy(script->bindings[button_index].id, element->id);
        ++button_index;
    }

    lua_pop(state, 1);

    if (button_index != project->ui.button_count){
        fprintf(stderr, "Project button count does not match document\n");
        return false;
    }

    for (size_t i = 0; i < button_index; ++i){
        if (has_handler[i]){
            project->ui.buttons[i].on_click = call_lua_button;
            project->ui.buttons[i].user_data = &script->bindings[i];
        }
    }

    script->project = project;

    script->bound = true;
    return true;
}

void ceng_ui_script_destroy(CengUIScript *script)
{
    if (script){
        lua_close(script->state);
        free(script);
    }
}
