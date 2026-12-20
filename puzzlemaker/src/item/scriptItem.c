#include "item/scriptItem.h"
#include "assetManager.h"
#include "cglm/vec3.h"
#include "cjson.h"
#include "dynList.h"
#include "error.h"
#include "export/script/api.h"
#include "item/item.h"
#include "jsonUtils.h"
#include "renderer/renderer.h"
#include "renderer/texture.h"
#include "scriptApi/api.h"
#include "utils.h"

#include <lua/lauxlib.h>
#include <lua/lua.h>
#include <lua/lualib.h>

static ItemCallbacks callbacks;

__attribute__((constructor)) static void scriptItemProcInit()
{
	callbacks.init = scriptItemInit;
	callbacks.exportItem = scriptItemExport;
	callbacks.render = scriptItemRender;
	callbacks.getBoundingBox = scriptItemGetBoundingBox;
	callbacks.save = scriptItemSave;
	callbacks.load = scriptItemLoad;
	callbacks.deleteItem = scriptItemDelete;
}

static Item* errorItem;
static void errorCallback()
{
	removeItem(errorItem);
	errorItem = 0;
}

void* loadScriptItemDef(cJSON* item, ItemDefinition* itemDef)
{
	itemDef->callbacks = &callbacks;
	ScriptItemDef* def = malloc(sizeof(ScriptItemDef));
	def->resources = 0;

	def->filename = jsonGetStrD(item, "filename");

	jsonGetVec3(item, "bound1", def->bound1);
	jsonGetVec3(item, "bound2", def->bound2);

	cJSON* j = jsonGetArrayC(item, "resources");
	if (j)
	{
		int len = cJSON_GetArraySize(j);
		def->resources = dynList_new(len, sizeof(ScriptItemResource));
		for (int i = 0; i < len; i++)
		{
			cJSON* resDef = jsonArrGetObject(j, i);
			ScriptItemResource* res = &def->resources[i];

			res->name = jsonGetStrD(resDef, "name");
			const char* type = jsonGetStr(resDef, "type");
			if (strcmp(type, "texture") == 0)
			{
				res->type = RESOURCE_TEXTURE;
				res->texture = malloc(sizeof(Texture));
				jsonGetEditorTex(resDef, "texture", res->texture, &res->flags);
				res->texture->flags = res->flags;
				itemDef->flags |= res->flags;
			}
			else if (strcmp(type, "mesh") == 0)
			{
				res->type = RESOURCE_MESH;
				const char* filename = jsonGetStr(resDef, "mesh");
				res->mesh = assetManagerLoadMesh(filename);
				res->flags = res->mesh->flags;
				itemDef->flags |= res->mesh->flags;
			}
			else
				errorf("bad type for resource %s\n", type);

			popStackFrame();
		}
		popStackFrame();
	}

	return def;
}

void scriptItemInit(Item* item)
{
	ScriptItemDef* def = item->def->data;
	ScriptItemData* data = malloc(sizeof(ScriptItemData));
	item->data = data;
	lua_State* l = luaL_newstate();
	data->l = l;
	glm_vec3_copy(def->bound1, data->bound1);
	glm_vec3_copy(def->bound2, data->bound2);

	luaL_openlibs(l);

	addUtilsApi(l);
	addItemApi(l, item);
	addVec2Api(l);
	addVec3Api(l);
	addMat4Api(l);
	addRendererApi(l);
	addEntityApi(l);
	addBrushApi(l);
	addStdlibApi(l);

	if (luaLoadFile(l, def->filename, item))
	{
		errorFunc = errorCallback;
		errorItem = item;
		return;
	}

	if (luaCallFunc(l, 0, 0))
	{
		errorFunc = errorCallback;
		errorItem = item;
		return;
	}

	printf("top %d\n", lua_gettop(l));
	lua_getglobal(l, "itemRender");
	if (lua_type(l, -1) != LUA_TFUNCTION)
	{
		printf("item missing itemRender function\n");
		lua_close(l);
		return;
	}
	lua_pop(l, 1);

	lua_getglobal(l, "itemExport");
	if (lua_type(l, -1) != LUA_TFUNCTION)
	{
		printf("item missing itemExport function\n");
		lua_close(l);
		return;
	}
	lua_pop(l, 1);
}

int scriptItemExport(Item* item)
{
	ScriptItemData* data = item->data;
	lua_State* l = data->l;
	lua_getglobal(l, "itemExport");
	return luaCallFunc(l, 0, 0);
}

void scriptItemRender(Item* item)
{
	setTransform(item->transform);
	ScriptItemData* data = item->data;
	lua_State* l = data->l;
	lua_getglobal(l, "itemRender");
	if (luaCallFunc(l, 0, 0))
	{
		errorFunc = errorCallback;
		errorItem = item;
		return;
	}
}

void scriptItemGetBoundingBox(Item* item, vec3 min, vec3 max)
{
	ScriptItemData* data = item->data;
	glm_vec3_copy(data->bound1, min);
	glm_vec3_copy(data->bound2, max);
}

static cJSON* luaTableToJson(lua_State* l);

void scriptItemSave(Item* item, cJSON* json)
{
	ScriptItemData* data = item->data;
	lua_State* l = data->l;
	lua_getglobal(l, "itemSave");
	if (lua_type(l, -1) != LUA_TFUNCTION)
	{
		lua_pop(l, 1);
		return;
	}
	luaCallFunc(l, 0, 1);

	if (lua_type(l, -1) != LUA_TTABLE)
		return;
	cJSON* j = luaTableToJson(l);
	cJSON_AddItemToObject(json, "data", j);
}

static void jsonToLuaTable(lua_State* l, cJSON* json);

void scriptItemLoad(Item* item, cJSON* json)
{
	ScriptItemData* data = item->data;
	lua_State* l = data->l;
	lua_getglobal(l, "itemLoad");
	if (lua_type(l, -1) != LUA_TFUNCTION)
	{
		lua_pop(l, 1);
		return;
	}

	cJSON* j = jsonGetObject(json, "data");
	jsonToLuaTable(l, json);
	popStackFrame();

	luaCallFunc(l, 1, 0);
}

cJSON* luaTableToJson(lua_State* l)
{
	cJSON* json = cJSON_CreateObject();
	int index = lua_absindex(l, -1);

	lua_pushnil(l);
	while (lua_next(l, index) != 0)
	{
		if (lua_type(l, -2) != LUA_TSTRING)
		{
			lua_pop(l, 1);
			continue;
		}

		const char* key = lua_tostring(l, -2);

		int type = lua_type(l, -1);
		switch (type)
		{
		case LUA_TNUMBER: {
			float num = lua_tonumber(l, -1);
			cJSON_AddNumberToObject(json, key, num);
			break;
		}
		case LUA_TBOOLEAN: {
			char num = lua_toboolean(l, -1);
			cJSON_AddBoolToObject(json, key, num);
			break;
		}
		case LUA_TSTRING: {
			const char* str = lua_tostring(l, -1);
			cJSON_AddStringToObject(json, key, str);
			break;
		}
		case LUA_TTABLE: {
			cJSON* j = luaTableToJson(l);
			cJSON_AddItemToObject(json, key, j);
			break;
		}
		}
	}
	return json;
}

void jsonToLuaTable(lua_State* l, cJSON* json)
{
	lua_newtable(l);
	cJSON* item = json->child;
	int len = cJSON_GetArraySize(json);

	int i = 0;
	while (1)
	{
		if (item == 0)
			break;
		switch (item->type)
		{
		case cJSON_Number:
			lua_pushnumber(l, item->valuedouble);
			break;
		case cJSON_True:
			lua_pushboolean(l, 1);
			break;
		case cJSON_False:
			lua_pushboolean(l, 0);
			break;
		case cJSON_String:
			lua_pushstring(l, item->valuestring);
			break;
		case cJSON_Object:
			jsonToLuaTable(l, item);
			break;
		default:
			lua_pushnil(l);
			break;
		}
		lua_setfield(l, -2, item->string);
		item = item->next;
		i++;
	}
}

void scriptItemDelete(Item* item)
{
	ScriptItemData* data = item->data;
	lua_State* l = data->l;
	lua_close(l);
}
