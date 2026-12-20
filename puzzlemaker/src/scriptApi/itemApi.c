#include "dynList.h"
#include "error.h"
#include "export/brush.h"
#include "export/entity.h"
#include "item/item.h"
#include "item/panel.h"
#include "item/scriptItem.h"
#include "item/volumeItem.h"
#include "lua/lauxlib.h"
#include "lua/lua.h"
#include "scriptApi/api.h"
#include "utils.h"
#include <lua.h>
#include <string.h>

// Item.getPosition(): vec3;
static int itemGetPosition(lua_State* l);
// Item.getRotation(): vec3;
static int itemGetRotation(lua_State* l);
// Item.getTransform(): mat4;
static int itemGetTransform(lua_State* l);
// Item.getType(): vec3;
static int itemGetType(lua_State* l);
// Item.getKv(string name): ItemKv
static int itemGetKv(lua_State* l);
// Item.getKvValue(string name): (number|boolean|string|vec3|vec4)
static int itemGetKvValue(lua_State* l);

// Item.defaultExport(): Entity?, Brush[]?;
static int itemDefaultExport(lua_State* l);

// Item.getSize(): (vec2|vec3);
static int itemGetSize(lua_State* l);
// Item.getTile(): vec2;
static int itemGetTile(lua_State* l);

// Item.instanceStr(string instance): string;
static int itemInstanceStr(lua_State* l);

// Item.getResource(): (Mesh|Texture);
static int itemGetResource(lua_State* l);
// Item.setBounds(vec3 min, vec3 max));
static int itemSetSize(lua_State* l);

// ItemKv:getValue(): (number|boolean|string|vec3|vec4);
static int itemKvGetValue(lua_State* l);
// ItemKv:setValue((number|boolean|string|vec3|vec4) value);
static int itemKvSetValue(lua_State* l);

void addItemApi(lua_State* l, Item* item)
{
	lua_newtable(l);
	lua_pushcfunction(l, itemGetPosition);
	lua_setfield(l, -2, "getPosition");
	lua_pushcfunction(l, itemGetRotation);
	lua_setfield(l, -2, "getRotation");
	lua_pushcfunction(l, itemGetTransform);
	lua_setfield(l, -2, "getTransform");
	lua_pushcfunction(l, itemGetType);
	lua_setfield(l, -2, "getType");
	lua_pushcfunction(l, itemGetKv);
	lua_setfield(l, -2, "getKv");
	lua_pushcfunction(l, itemGetKvValue);
	lua_setfield(l, -2, "getKvValue");
	lua_pushcfunction(l, itemDefaultExport);
	lua_setfield(l, -2, "defaultExport");

	lua_pushcfunction(l, itemInstanceStr);
	lua_setfield(l, -2, "instanceStr");

	if (item->def->type != ITEM_TYPE_ENTITY)
	{
		lua_pushcfunction(l, itemGetSize);
		lua_setfield(l, -2, "getSize");
		lua_pushcfunction(l, itemGetTile);
		lua_setfield(l, -2, "getTile");
	}

	if (item->def->type == ITEM_TYPE_SCRIPT)
	{
		lua_pushcfunction(l, itemGetResource);
		lua_setfield(l, -2, "getResource");
		lua_pushcfunction(l, itemSetSize);
		lua_setfield(l, -2, "setBounds");
	}

	lua_pushfstring(l, "%s%d", item->def->name, item->index);
	lua_setfield(l, -2, "name");

	lua_pushlightuserdata(l, item);
	lua_setfield(l, -2, "data");

	lua_setglobal(l, "Item");

	luaL_newmetatable(l, "ItemKv");
	lua_newtable(l);
	lua_pushcfunction(l, itemKvGetValue);
	lua_setfield(l, -2, "getValue");
	lua_pushcfunction(l, itemKvSetValue);
	lua_setfield(l, -2, "setValue");
	lua_setfield(l, -2, "__index");
	lua_pushstring(l, "ItemKv");
	lua_setfield(l, -2, "__name");
	lua_pop(l, 1);
}

#define luaGetItem()                                                                                                   \
	lua_getglobal(l, "Item");                                                                                          \
	lua_getfield(l, -1, "data");                                                                                       \
	Item* item = lua_touserdata(l, -1);                                                                                \
	lua_pop(l, 2)

int itemGetPosition(lua_State* l)
{
	luaGetItem();
	luaPushVec3(l, item->pos);
	return 1;
}

int itemGetRotation(lua_State* l)
{
	luaGetItem();
	luaPushVec3(l, item->dir);
	return 1;
}

int itemGetTransform(lua_State* l)
{
	luaGetItem();
	mat4 mat;

	vec3 pos;
	vec3 rot;
	memcpy(pos, item->pos, sizeof(vec3));
	memcpy(rot, item->dir, sizeof(vec3));

	rot[0] = glm_rad(rot[0]);
	rot[1] = glm_rad(rot[1]);
	rot[2] = glm_rad(rot[2]);

	glm_euler_yxz(rot, mat);
	mat[3][0] = pos[0];
	mat[3][1] = pos[1];
	mat[3][2] = pos[2];

	luaPushMat4(l, mat);

	return 1;
}

int itemGetType(lua_State* l)
{
	luaGetItem();
	lua_pushstring(l, item->def->name);
	return 1;
}

int itemGetKv(lua_State* l)
{
	luaGetItem();
	if (lua_type(l, 1) != LUA_TSTRING)
		luaL_error(l, "bad arg 1, expected string");

	const char* kvName = lua_tostring(l, 1);

	int kvCount = dynList_size(item->kv);
	for (int i = 0; i < kvCount; i++)
	{
		ItemKv* kv = &item->kv[i];
		ItemKvDef* def = kv->def;
		if (strcmp(def->name, kvName))
			continue;
		lua_newtable(l);
		lua_pushlightuserdata(l, kv);
		lua_setfield(l, -2, "data");
		luaL_getmetatable(l, "ItemKv");
		lua_setmetatable(l, -2);
		return 1;
	}
	luaL_error(l, "invalid key name `%s`", kvName);
	return 0;
}

int itemGetKvValue(lua_State* l)
{
	luaGetItem();
	if (lua_type(l, 1) != LUA_TSTRING)
		luaL_error(l, "bad arg 1, expected string");

	const char* kvName = lua_tostring(l, 1);

	int kvCount = dynList_size(item->kv);
	for (int i = 0; i < kvCount; i++)
	{
		ItemKv* kv = &item->kv[i];
		ItemKvDef* def = kv->def;
		if (strcmp(def->name, kvName))
			continue;
		int type = def->type & ~(TYPE_INSTANCE);
		if (type == TYPE_INT)
			lua_pushnumber(l, kv->value.i);
		if (type == TYPE_BOOL)
			lua_pushboolean(l, kv->value.b);
		if (type == TYPE_FLOAT)
			lua_pushnumber(l, kv->value.f);
		if (type == TYPE_STRING)
			lua_pushstring(l, kv->value.s);
		if (type == TYPE_VEC3)
			luaPushVec3(l, kv->value.v);
		if (type == TYPE_VEC4)
		{
			lua_newtable(l);
			lua_pushnumber(l, kv->value.v[0]);
			lua_seti(l, -2, 1);
			lua_pushnumber(l, kv->value.v[1]);
			lua_seti(l, -2, 2);
			lua_pushnumber(l, kv->value.v[2]);
			lua_seti(l, -2, 3);
			lua_pushnumber(l, kv->value.v[3]);
			lua_seti(l, -2, 4);
		}
		if (type == TYPE_COLOR3)
		{
			lua_newtable(l);
			lua_pushnumber(l, kv->value.v[0] * 255);
			lua_seti(l, -2, 1);
			lua_pushnumber(l, kv->value.v[1] * 255);
			lua_seti(l, -2, 2);
			lua_pushnumber(l, kv->value.v[2] * 255);
			lua_seti(l, -2, 3);
		}
		if (type == TYPE_COLOR4)
		{
			lua_newtable(l);
			lua_pushnumber(l, kv->value.v[0] * 255);
			lua_seti(l, -2, 1);
			lua_pushnumber(l, kv->value.v[1] * 255);
			lua_seti(l, -2, 2);
			lua_pushnumber(l, kv->value.v[2] * 255);
			lua_seti(l, -2, 3);
			lua_pushnumber(l, kv->value.v[3] * 255);
			lua_seti(l, -2, 4);
		}
		if (type == TYPE_PICKER)
		{
			if (kv->value.i == -1)
				lua_pushnil(l);
			else
			{
				Item* target = getItem(kv->value.i);
				char buf[64];
				snprintf(buf, 64, "%s%d", target->def->name, target->index);
				lua_pushstring(l, buf);
			}
		}

		if (type & TYPE_DROPDOWN)
		{
			int type2 = type & ~(TYPE_DROPDOWN);
			lua_pushnumber(l, kv->value.i);
			if (type2 == TYPE_INT)
				lua_pushnumber(l, kv->def->dropValues[kv->value.i].i);
			if (type2 == TYPE_STRING)
				lua_pushstring(l, kv->def->dropValues[kv->value.i].s);
			return 2;
		}
		return 1;
	}
	luaL_error(l, "invalid key name `%s`", kvName);
	return 0;
}

int itemGetSize(lua_State* l)
{
	luaGetItem();
	if (item->def->type == ITEM_TYPE_PANEL)
	{
		PanelData* data = item->data;
		luaPushVec2(l, data->size);
		return 1;
	}
	if (item->def->type == ITEM_TYPE_VOLUME)
	{
		VolumeItemData* data = item->data;
		luaPushVec3(l, data->size);
		return 1;
	}
	luaL_error(l, "getSize() must be called on panel or volume item");
	return 0;
}

int itemGetTile(lua_State* l)
{
	luaGetItem();
	if (item->def->type == ITEM_TYPE_PANEL)
	{
		PanelData* data = item->data;
		vec2 tile = {data->tile[0], data->tile[1]};
		luaPushVec2(l, tile);
		return 1;
	}
	luaL_error(l, "getTile() must be called on panel item");
	return 0;
}

int itemInstanceStr(lua_State* l)
{
	luaGetItem();
	if (lua_type(l, 1) != LUA_TSTRING)
		luaL_error(l, "bad arg 1, expected string");

	const char* s = lua_tostring(l, 1);

	int offset = 0;
	int res = 0;
	initErrorStackD("instanceStr", res);
	if (res)
		luaL_error(l, getError());

	Package* package = processPackageString(item->def->package, s, &offset);
	lua_pushfstring(l, "pmInstances/%s/%s", package->name, s + offset);

	return 1;
}

int itemDefaultExport(lua_State* l)
{
	luaGetItem();
	if (item->def->flags & ITEM_FLAGS_NODEFAULTEXPORT)
		luaL_error(l, "default export has been disabled for this item");
	Entity* entityList = getEntityList();
	Brush* brushList = getBrushArray();
	int entityCount = dynList_size(entityList);
	int brushCount = dynList_size(brushList);

	item->def->callbacks->exportItem(item);

	entityList = getEntityList();
	brushList = getBrushArray();

	int newEntityCount = dynList_size(entityList);
	int newBrushCount = dynList_size(brushList);

	if (entityCount != newEntityCount)
	{
		for (int i = entityCount; i < newEntityCount; i++)
		{
			Entity* ent = &entityList[i];
			lua_newtable(l);
			luaL_getmetatable(l, "entity");
			lua_setmetatable(l, -2);

			long long id = ent->id;
			lua_pushlightuserdata(l, (void*)id);
			lua_setfield(l, -2, "id");
		}
	}
	else
		lua_pushnil(l);
	if (brushCount != newBrushCount)
	{
		lua_newtable(l);
		int j = 1;
		for (int i = brushCount; i < newBrushCount; i++)
		{
			Brush* brush = &brushList[i];
			for (int k = 0; k < 6; k++)
				brush->sides[k].material = strdup(brush->sides[k].material);
			brush->script = 1;

			long long id = brush->id;
			lua_newtable(l);
			lua_pushlightuserdata(l, (void*)id);
			lua_setfield(l, -2, "id");
			luaL_getmetatable(l, "brush");
			lua_setmetatable(l, -2);
			lua_seti(l, -2, j++);
		}
	}
	else
		lua_pushnil(l);
	return 2;
}

int itemKvGetValue(lua_State* l)
{
	if (lua_type(l, 1) != LUA_TTABLE)
		luaL_typeerror(l, 1, "ItemKv");
	lua_getfield(l, 1, "data");
	if (lua_type(l, -1) != LUA_TLIGHTUSERDATA)
		luaL_typeerror(l, 1, "ItemKv");

	ItemKv* kv = lua_touserdata(l, -1);

	ItemKvDef* def = kv->def;
	int type = def->type & ~(TYPE_INSTANCE);
	if (type == TYPE_INT)
		lua_pushnumber(l, kv->value.i);
	if (type == TYPE_BOOL)
		lua_pushboolean(l, kv->value.b);
	if (type == TYPE_FLOAT)
		lua_pushnumber(l, kv->value.f);
	if (type == TYPE_STRING)
		lua_pushstring(l, kv->value.s);
	if (type == TYPE_VEC3)
		luaPushVec3(l, kv->value.v);
	if (type == TYPE_VEC4)
	{
		lua_newtable(l);
		lua_pushnumber(l, kv->value.v[0]);
		lua_seti(l, -2, 1);
		lua_pushnumber(l, kv->value.v[1]);
		lua_seti(l, -2, 2);
		lua_pushnumber(l, kv->value.v[2]);
		lua_seti(l, -2, 3);
		lua_pushnumber(l, kv->value.v[3]);
		lua_seti(l, -2, 4);
	}
	if (type == TYPE_COLOR3)
	{
		lua_newtable(l);
		lua_pushnumber(l, kv->value.v[0] * 255);
		lua_seti(l, -2, 1);
		lua_pushnumber(l, kv->value.v[1] * 255);
		lua_seti(l, -2, 2);
		lua_pushnumber(l, kv->value.v[2] * 255);
		lua_seti(l, -2, 3);
	}
	if (type == TYPE_COLOR4)
	{
		lua_newtable(l);
		lua_pushnumber(l, kv->value.v[0] * 255);
		lua_seti(l, -2, 1);
		lua_pushnumber(l, kv->value.v[1] * 255);
		lua_seti(l, -2, 2);
		lua_pushnumber(l, kv->value.v[2] * 255);
		lua_seti(l, -2, 3);
		lua_pushnumber(l, kv->value.v[3] * 255);
		lua_seti(l, -2, 4);
	}
	if (type == TYPE_PICKER)
	{
		if (kv->value.i == -1)
			lua_pushnil(l);
		else
		{
			Item* target = getItem(kv->value.i);
			char buf[64];
			snprintf(buf, 64, "%s%d", target->def->name, target->index);
			lua_pushstring(l, buf);
		}
	}

	if (type & TYPE_DROPDOWN)
	{
		int type2 = type & ~(TYPE_DROPDOWN);
		lua_pushnumber(l, kv->value.i);
		if (type2 == TYPE_INT)
			lua_pushnumber(l, kv->def->dropValues[kv->value.i].i);
		if (type2 == TYPE_STRING)
			lua_pushstring(l, kv->def->dropValues[kv->value.i].s);
		return 2;
	}
	return 1;
}

static int luaGetInt(lua_State* l, int index)
{
	if (lua_type(l, index) != LUA_TNUMBER)
		luaL_typeerror(l, index, "number");
	return lua_tointeger(l, index);
}

static float luaGetFloat(lua_State* l, int index)
{
	if (lua_type(l, index) != LUA_TNUMBER)
		luaL_typeerror(l, index, "number");
	return lua_tonumber(l, index);
}

static char luaGetBool(lua_State* l, int index)
{
	if (lua_type(l, index) != LUA_TBOOLEAN)
		luaL_typeerror(l, index, "boolean");
	return lua_toboolean(l, index);
}

static const char* luaGetStr(lua_State* l, int index)
{
	if (lua_type(l, index) != LUA_TSTRING)
		luaL_typeerror(l, index, "string");
	return lua_tostring(l, index);
}

int itemKvSetValue(lua_State* l)
{
	if (lua_type(l, 1) != LUA_TTABLE)
		luaL_typeerror(l, 1, "ItemKv");
	lua_getfield(l, 1, "data");
	if (lua_type(l, -1) != LUA_TLIGHTUSERDATA)
		luaL_typeerror(l, 1, "ItemKv");

	ItemKv* kv = lua_touserdata(l, -1);

	ItemKvDef* def = kv->def;
	int type = def->type & ~(TYPE_INSTANCE);
	if (type == TYPE_INT)
		kv->value.i = luaGetInt(l, 2);
	if (type == TYPE_BOOL)
		kv->value.b = luaGetBool(l, 2);
	if (type == TYPE_FLOAT)
		kv->value.f = luaGetFloat(l, 2);
	if (type == TYPE_STRING)
		strncpy(kv->value.s, luaGetStr(l, 2), 256);
	if (type == TYPE_VEC3)
		luaGetVec3(l, 2, kv->value.v);
	if (type == TYPE_VEC4)
		luaGetVec4(l, 2, kv->value.v);
	if (type == TYPE_COLOR3)
	{
		luaGetVec3(l, 2, kv->value.v);
		kv->value.v[0] /= 255;
		kv->value.v[1] /= 255;
		kv->value.v[2] /= 255;
	}
	if (type == TYPE_COLOR4)
	{
		luaGetVec4(l, 2, kv->value.v);
		kv->value.v[0] /= 255;
		kv->value.v[1] /= 255;
		kv->value.v[2] /= 255;
		kv->value.v[3] /= 255;
	}

	if (type & TYPE_DROPDOWN)
	{
		int s = dynList_size(kv->def->dropValues);
		int i = luaGetInt(l, 2);
		if (i < 0 || i >= s)
			luaL_argerror(l, 2, "value out of range");
	}
	return 0;
}

int itemGetResource(lua_State* l)
{
	luaGetItem();
	if (lua_type(l, 1) != LUA_TSTRING)
		luaL_typeerror(l, 1, "string");

	const char* resName = lua_tostring(l, 1);

	ScriptItemDef* data = item->def->data;
	ScriptItemResource* resources = data->resources;

	int resCount = dynList_size(resources);
	for (int i = 0; i < resCount; i++)
	{
		ScriptItemResource* res = &resources[i];
		if (strcmp(res->name, resName))
			continue;

		if (res->type == RESOURCE_MESH)
			luaPushMesh(l, res->mesh);
		if (res->type == RESOURCE_TEXTURE)
			luaPushTexture(l, res->texture);

		return 1;
	}
	luaL_error(l, "invalid resource name `%s`", resName);
	return 0;
}

static int itemSetSize(lua_State* l)
{
	luaGetItem();

	vec3 bound1;
	vec3 bound2;
	luaGetVec3(l, 1, bound1);
	luaGetVec3(l, 2, bound2);

	ScriptItemData* data = item->data;
	data->bound1[0] = min(bound1[0], bound2[0]);
	data->bound1[1] = min(bound1[1], bound2[1]);
	data->bound1[2] = min(bound1[2], bound2[2]);

	data->bound2[0] = max(bound1[0], bound2[0]);
	data->bound2[1] = max(bound1[1], bound2[1]);
	data->bound2[2] = max(bound1[2], bound2[2]);
	return 0;
}
