#include "export/brush.h"
#include "lua/lauxlib.h"
#include "lua/lua.h"
#include "scriptApi/api.h"
#include "utils.h"
#include <string.h>

#define exportCheck()                                                                                                  \
	if (scriptMode != SCRIPT_EXPORT)                                                                                   \
		luaL_error(l, "can only call export functions during item export");

static int brushNew(lua_State* l);
static int brushSetTexture(lua_State* l);
static int brushTransform(lua_State* l);
static int brushTransformMat(lua_State* l);

Brush* luaGetBrush(lua_State* l, int pos)
{
	if (lua_type(l, pos) != LUA_TTABLE)
		luaL_typeerror(l, pos, "brush");

	lua_getfield(l, pos, "id");
	if (lua_type(l, -1) != LUA_TLIGHTUSERDATA)
		luaL_argerror(l, pos, "invalid brush");

	long long id = (long long)lua_touserdata(l, -1);
	lua_pop(l, 1);
	return &getBrushArray()[id];
}

void addBrushApi(lua_State* l)
{
	lua_newtable(l);

	luaL_newmetatable(l, "brush");
	lua_newtable(l);
	lua_pushcfunction(l, brushSetTexture);
	lua_setfield(l, -2, "setTexture");
	lua_pushcfunction(l, brushTransform);
	lua_setfield(l, -2, "transform");
	lua_pushcfunction(l, brushTransformMat);
	lua_setfield(l, -2, "transformMat");
	lua_setfield(l, -2, "__index");
	lua_pushstring(l, "brush");
	lua_setfield(l, -2, "__name");

	lua_setmetatable(l, -2);

	lua_pushcfunction(l, brushNew);
	lua_setfield(l, -2, "new");

	lua_setglobal(l, "Brush");
}

static int brushNew(lua_State* l)
{
	exportCheck();
	vec3 start;
	vec3 end;

	luaGetVec3(l, 1, start);
	luaGetVec3(l, 2, end);

	Brush* b = exportCreateBrush(start, end);
	b->script = 1;

	long long id = b->id;
	lua_newtable(l);
	lua_pushlightuserdata(l, (void*)id);
	lua_setfield(l, -2, "id");
	luaL_getmetatable(l, "brush");
	lua_setmetatable(l, -2);
	return 1;
}

static int brushSetTexture(lua_State* l)
{
	exportCheck();
	if (lua_gettop(l) == 3)
		lua_pushnil(l);

	Brush* brush = luaGetBrush(l, 1);

	if (lua_type(l, 2) != LUA_TNUMBER)
		luaL_typeerror(l, 2, "number");
	if (lua_type(l, 3) != LUA_TSTRING)
		luaL_typeerror(l, 3, "number");

	char type = lua_type(l, 4);
	if (type != LUA_TNIL && type != LUA_TTABLE)
		luaL_typeerror(l, 4, "table?");

	char dir = lua_tonumber(l, 2);
	if (dir < 0 || dir > 5)
		luaL_argerror(l, 2, "value is out of range");

	const char* texName = lua_tostring(l, 3);

	Side* side = &brush->sides[dir];

	if (side->material)
		free((char*)side->material);
	side->material = strdup(texName);

	if (type == LUA_TTABLE)
	{
		lua_getfield(l, 4, "texSize");
		type = lua_type(l, -1);
		if (type != LUA_TNIL)
		{
			if (type != LUA_TNUMBER)
				luaL_argerror(l, 4, "bad type for field 'texSize', expected number?");
			side->texHeight = lua_tonumber(l, -1);
			side->texWidth = side->texHeight;
		}
		lua_pop(l, 1);

		lua_getfield(l, 4, "lightmapScale");
		type = lua_type(l, -1);
		if (type != LUA_TNIL)
		{
			if (type != LUA_TNUMBER)
				luaL_argerror(l, 4, "bad type for field 'lightmapScale', expected number?");
			side->lightmapscale = lua_tonumber(l, -1);
		}
		lua_pop(l, 1);

		lua_getfield(l, 4, "alignment");
		type = lua_type(l, -1);
		if (type != LUA_TNIL)
		{
			if (type != LUA_TNUMBER)
				luaL_argerror(l, 4, "bad type for field 'alignment', expected number?");
			side->alignment = lua_tonumber(l, -1);
			if (side->alignment < 0 || side->alignment > 5)
				luaL_argerror(l, 4, "bad type for field 'alignment', value out of range");
		}
		lua_pop(l, 1);

		lua_getfield(l, 4, "uOffset");
		type = lua_type(l, -1);
		if (type != LUA_TNIL)
		{
			if (type != LUA_TNUMBER)
				luaL_argerror(l, 4, "bad type for field 'uOffset', expected number?");
			side->uoff = lua_tonumber(l, -1);
		}
		lua_pop(l, 1);

		lua_getfield(l, 4, "vOffset");
		type = lua_type(l, -1);
		if (type != LUA_TNIL)
		{
			if (type != LUA_TNUMBER)
				luaL_argerror(l, 4, "bad type for field 'vOffset', expected number?");
			side->voff = lua_tonumber(l, -1);
		}
		lua_pop(l, 1);

		lua_getfield(l, 4, "uScale");
		type = lua_type(l, -1);
		if (type != LUA_TNIL)
		{
			if (type != LUA_TNUMBER)
				luaL_argerror(l, 4, "bad type for field 'uScale', expected number?");
			side->uScale = lua_tonumber(l, -1);
		}
		lua_pop(l, 1);

		lua_getfield(l, 4, "vScale");
		type = lua_type(l, -1);
		if (type != LUA_TNIL)
		{
			if (type != LUA_TNUMBER)
				luaL_argerror(l, 4, "bad type for field 'vScale', expected number?");
			side->vScale = lua_tonumber(l, -1);
		}
		lua_pop(l, 1);

		lua_getfield(l, 4, "rotation");
		type = lua_type(l, -1);
		if (type != LUA_TNIL)
		{
			if (type != LUA_TNUMBER)
				luaL_argerror(l, 4, "bad type for field 'rotation', expected number?");
			side->rotation = lua_tonumber(l, -1);
		}
		lua_pop(l, 1);
	}

	return 0;
}

static int brushTransform(lua_State* l)
{
	exportCheck();
	Brush* brush = luaGetBrush(l, 1);

	vec3 pos;
	vec3 rot;

	luaGetVec3(l, 2, pos);
	luaGetVec3(l, 3, rot);

	rot[0] = glm_rad(rot[0]);
	rot[1] = glm_rad(rot[1]);
	rot[2] = glm_rad(rot[2]);

	mat4 transform;
	glm_euler_yxz(rot, transform);
	transform[3][0] = pos[0];
	transform[3][1] = pos[1];
	transform[3][2] = pos[2];

	rot[0] = glm_rad(brush->rot[0]);
	rot[1] = glm_rad(brush->rot[1]);
	rot[2] = glm_rad(brush->rot[2]);

	mat4 trans2;
	glm_euler_yxz(rot, trans2);
	trans2[3][0] = brush->pos[0];
	trans2[3][1] = brush->pos[1];
	trans2[3][2] = brush->pos[2];

	glm_mat4_mul(transform, trans2, trans2);

	brush->pos[0] = trans2[3][0];
	brush->pos[1] = trans2[3][1];
	brush->pos[2] = trans2[3][2];

	getEulerAngles(trans2, rot);
	brush->rot[0] = glm_deg(rot[0]);
	brush->rot[1] = glm_deg(rot[1]);
	brush->rot[2] = glm_deg(rot[2]);

	for (int i = 0; i < 6; i++)
	{
		Side* side = &brush->sides[i];

		for (int j = 0; j < 4; j++)
			glm_mat4_mulv3(transform, side->verts[j], 1, side->verts[j]);
	}
	return 0;
}

static int brushTransformMat(lua_State* l)
{
	exportCheck();
	Brush* brush = luaGetBrush(l, 1);

	mat4 transform;
	luaGetMat4(l, 2, transform);

	vec3 rot;
	rot[0] = glm_rad(brush->rot[0]);
	rot[1] = glm_rad(brush->rot[1]);
	rot[2] = glm_rad(brush->rot[2]);

	vec3 pos;
	mat4 trans2;
	glm_euler_yxz(rot, trans2);
	trans2[3][0] = brush->pos[0];
	trans2[3][1] = brush->pos[1];
	trans2[3][2] = brush->pos[2];

	glm_mat4_mul(transform, trans2, trans2);

	brush->pos[0] = trans2[3][0];
	brush->pos[1] = trans2[3][1];
	brush->pos[2] = trans2[3][2];

	getEulerAngles(trans2, rot);
	brush->rot[0] = glm_deg(rot[0]);
	brush->rot[1] = glm_deg(rot[1]);
	brush->rot[2] = glm_deg(rot[2]);

	for (int i = 0; i < 6; i++)
	{
		Side* side = &brush->sides[i];

		for (int j = 0; j < 4; j++)
			glm_mat4_mulv3(transform, side->verts[j], 1, side->verts[j]);
	}
	return 0;
}
