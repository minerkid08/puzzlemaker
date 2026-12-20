#include "export/script/api.h"
#include "item/item.h"
#include "scriptApi/api.h"

#include <lua/lauxlib.h>
#include <lua/lua.h>
#include <lua/lualib.h>

static Item* item;

int runExportScript(Item* item2)
{
	item = item2;

	lua_State* l = luaL_newstate();
	luaL_openlibs(l);

	lua_pushnil(l);
	lua_setglobal(l, "io");

	addBrushApi(l);
	addUtilsApi(l);
	addEntityApi(l);
	addItemApi(l, item);
	addVec2Api(l);
	addVec3Api(l);
	addMat4Api(l);
	addStdlibApi(l);

	if (luaLoadFile(l, item->def->exportScript, item))
		goto err;
	if (luaCallFunc(l, 0, 0))
		goto err;

	lua_close(l);
	return 0;
err:
	lua_close(l);
	return 1;
}
