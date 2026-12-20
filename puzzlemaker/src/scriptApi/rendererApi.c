#include "cglm/types.h"
#include "lua/lauxlib.h"
#include "lua/lua.h"
#include "renderer/mesh.h"
#include "renderer/renderer.h"
#include "renderer/texture.h"
#include "scriptApi/api.h"
#include <lua.h>

int scriptMode;

// Renderer.setTransform(mat4 transform)
static int rendererSetTransform(lua_State* l);
// Renderer.renderMesh(Mesh mesh, mat4? transform)
static int rendererRenderMesh(lua_State* l);
// Renderer.renderQuad(vec3 pos, vec2 size, number dir, Texture texture, mat4? transform);
static int rendererRenderQuad(lua_State* l);

void addRendererApi(lua_State* l)
{
	lua_newtable(l);
	lua_pushcfunction(l, rendererSetTransform);
	lua_setfield(l, -2, "setTransform");
	lua_pushcfunction(l, rendererRenderMesh);
	lua_setfield(l, -2, "renderMesh");
	lua_pushcfunction(l, rendererRenderQuad);
	lua_setfield(l, -2, "renderQuad");
	lua_setglobal(l, "Renderer");

	luaL_newmetatable(l, "Mesh");
	lua_pushstring(l, "Mesh");
	lua_setfield(l, -2, "__name");
	lua_pop(l, 1);

	luaL_newmetatable(l, "Texture");
	lua_pushstring(l, "Texture");
	lua_setfield(l, -2, "__name");
	lua_pop(l, 1);
}

void luaPushMesh(lua_State* l, Mesh* mesh)
{
	lua_newtable(l);
	lua_pushlightuserdata(l, mesh);
	lua_setfield(l, -2, "mesh");
	luaL_getmetatable(l, "Mesh");
	lua_setmetatable(l, -2);
}

void luaPushTexture(lua_State* l, Texture* texture)
{
	lua_newtable(l);
	lua_pushlightuserdata(l, texture);
	lua_setfield(l, -2, "texture");
	luaL_getmetatable(l, "Texture");
	lua_setmetatable(l, -2);
}

Mesh* luaGetMesh(lua_State* l, int pos)
{
	if (lua_type(l, pos) != LUA_TTABLE)
		luaL_typeerror(l, pos, "Mesh");

	lua_getfield(l, pos, "mesh");
	if (lua_type(l, -1) != LUA_TLIGHTUSERDATA)
		luaL_typeerror(l, pos, "Mesh");

	Mesh* m = lua_touserdata(l, -1);
	lua_pop(l, 1);
	return m;
}

Texture* luaGetTexture(lua_State* l, int pos)
{
	if (lua_type(l, pos) != LUA_TTABLE)
		luaL_typeerror(l, pos, "Texture");

	lua_getfield(l, pos, "texture");
	if (lua_type(l, -1) != LUA_TLIGHTUSERDATA)
		luaL_typeerror(l, pos, "Texture");

	Texture* t = lua_touserdata(l, -1);
	lua_pop(l, 1);
	return t;
}

extern mat4 rendererTransform;

int rendererSetTransform(lua_State* l)
{
	if (scriptMode != SCRIPT_RENDER)
		luaL_error(l, "can only call render functions during item render");
	luaGetMat4(l, 1, rendererTransform);
	return 0;
}

int rendererRenderMesh(lua_State* l)
{
	if (scriptMode != SCRIPT_RENDER)
		luaL_error(l, "can only call render functions during item render");
	Mesh* mesh = luaGetMesh(l, 1);
	if (lua_type(l, 2) == LUA_TNONE)
		renderMesh(mesh, rendererTransform);
	else
	{
		mat4 mat;
		luaGetMat4(l, 2, mat);
		renderMesh(mesh, mat);
	}
	return 0;
}

int rendererRenderQuad(lua_State* l)
{
	if (scriptMode != SCRIPT_RENDER)
		luaL_error(l, "can only call render functions during item render");
	vec3 pos;
	luaGetVec3(l, 1, pos);

	vec2 size;
	luaGetVec2(l, 2, size);

	if (lua_type(l, 3) != LUA_TNUMBER)
		luaL_typeerror(l, 3, "number");
	int dir = lua_tonumber(l, -1);
	if (dir < 0 || dir >= 6)
		luaL_argerror(l, 3, "value out of range");

	Texture* texture = luaGetTexture(l, 4);

	vec3 verts[4];
	genVerts(dir, pos, size, verts);

	if (lua_type(l, 4) == LUA_TNONE)
		drawRect(verts, texture);
	else
	{
		mat4 mat;
		luaGetMat4(l, 2, mat);
		setTransform(mat);
		drawRect(verts, texture);
	}

	return 0;
}
