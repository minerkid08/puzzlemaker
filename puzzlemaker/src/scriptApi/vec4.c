#include <cglm/cglm.h>
#include <lua/lauxlib.h>
#include <lua/lua.h>

void luaGetVec4(lua_State* l, int pos, vec3 out)
{
	if (lua_type(l, pos) != LUA_TTABLE)
		luaL_typeerror(l, pos, "vec4");

	lua_geti(l, pos, 1);
	if (lua_type(l, -1) != LUA_TNUMBER)
		luaL_argerror(l, pos, "bad type for index 1, expected number");
	out[0] = lua_tonumber(l, -1);

	lua_geti(l, pos, 2);
	if (lua_type(l, -1) != LUA_TNUMBER)
		luaL_argerror(l, pos, "bad type for index 2, expected number");
	out[1] = lua_tonumber(l, -1);

	lua_geti(l, pos, 3);
	if (lua_type(l, -1) != LUA_TNUMBER)
		luaL_argerror(l, pos, "bad type for index 3, expected number");
	out[2] = lua_tonumber(l, -1);

	lua_geti(l, pos, 4);
	if (lua_type(l, -1) != LUA_TNUMBER)
		luaL_argerror(l, pos, "bad type for index 4, expected number");
	out[3] = lua_tonumber(l, -1);

	lua_pop(l, 4);
}

void luaPushVec4(lua_State* l, vec3 vec)
{
	lua_newtable(l);
	lua_setmetatable(l, -2);
	lua_pushnumber(l, vec[0]);
	lua_seti(l, -2, 1);
	lua_pushnumber(l, vec[1]);
	lua_seti(l, -2, 2);
	lua_pushnumber(l, vec[2]);
	lua_seti(l, -2, 3);
	lua_pushnumber(l, vec[3]);
	lua_seti(l, -2, 4);
}
