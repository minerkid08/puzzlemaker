#pragma once

#include "export/brush.h"
#include "export/entity.h"
#include <lua/lua.h>

#define exportCheck()                                                                                                  \
	if (scriptMode != SCRIPT_EXPORT)                                                                                   \
		luaL_error(l, "can only call export functions during item export");

void addBrushApi(lua_State* l);
void addEntityApi(lua_State* l);

Entity* luaGetEntity(lua_State* l, int pos);
Brush* luaGetBrush(lua_State* l, int pos);
