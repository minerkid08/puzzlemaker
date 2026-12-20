#include <lua/lauxlib.h>
#include <lua/lua.h>
#include <lua/lualib.h>
#include <string.h>

#include "error.h"
#include "export/export.h"
#include "item/item.h"
#include "packages/package.h"
#include "scriptApi/api.h"
#include "stdlib.h"
#include "utils.h"

static int print(lua_State* l)
{
	int n = lua_gettop(l);
	int i;
	for (i = 1; i <= n; i++)
	{
		size_t len;
		const char* s = luaL_tolstring(l, i, &len);
		if (i > 1)
			writeMessage("\t");
		writeMessage(s);
		lua_pop(l, 1);
	}
	writeMessage("\n");
	return 0;
}

static int handleError(lua_State* l)
{
	lua_pushvalue(l, 1);
	lua_pushstring(l, "\n\n");
	luaL_traceback(l, l, 0, 1);
	lua_concat(l, 3);
	return 1;
}

static const char* getnextfilename(char** path, char* end)
{
	char* sep;
	char* name = *path;
	if (name == end)
		return 0;
	else if (*name == '\0')
	{
		*name = ';';
		name++;
	}
	sep = strchr(name, ';');
	if (sep == 0)
		sep = end;
	*sep = '\0';
	*path = sep;
	return name;
}

static int searcher(lua_State* l)
{
	lua_getglobal(l, "Item");
	lua_getfield(l, -1, "data");
	Item* item = lua_touserdata(l, -1);
	lua_pop(l, 2);

	int offset = 0;
	const char* filename = luaL_checkstring(l, -1);
	const char* path = "scripts/?.lua;scripts/?/init.lua";

	filename = luaL_gsub(l, filename, ".", "/");
	Package* package = processPackageString2(item->def->package, filename, &offset);
	if (package == 0)
	{
		luaL_where(l, 1);
		lua_pushfstring(l, "error loading %s\nno enabled package with the name %s\n", filename, packageName);
		lua_concat(l, 2);
		clearError();
		lua_error(l);
	}

	luaL_Buffer b;
	luaL_buffinit(l, &b);
	luaL_addgsub(&b, path, "?", filename + offset);
	luaL_addchar(&b, 0);

	char* pathList = luaL_buffaddr(&b);
	char* endPathList = pathList + luaL_bufflen(&b) - 1;
	const char* file;

	while ((file = getnextfilename(&pathList, endPathList)) != 0)
	{
		if (packageContainsFile(package, file))
		{
			int fileLen;
			void* data = readPackageFile(package, file, &fileLen);
			char* buf = strdupf("@__%s__/%s", package->name, file);

			if (luaL_loadbuffer(l, data, fileLen, buf))
			{
				free(buf);
				free(data);
				return luaL_error(l, "error loading module '%s' from file '%s':\n\t%s", lua_tostring(l, 1), file,
								  lua_tostring(l, -1));
			}

			free(buf);
			free(data);
			lua_pushstring(l, file);
			return 2;
		}
	}

	pathList = luaL_buffaddr(&b);
	luaL_Buffer errBuf;
	luaL_buffinit(l, &errBuf);
	luaL_addstring(&errBuf, "no file '");
	luaL_addgsub(&errBuf, pathList, ";", "'\n\tno file '");
	luaL_addstring(&errBuf, "'");
	luaL_pushresult(&errBuf);
	return 1;
}

void addStdlibApi(lua_State* l)
{
	lua_pushcfunction(l, handleError);
	lua_getglobal(l, "package");
	lua_getfield(l, -1, "searchers");
	lua_pushcfunction(l, searcher);
	lua_seti(l, -2, 2);
	lua_pushnil(l);
	lua_seti(l, -2, 3);
	lua_pushnil(l);
	lua_seti(l, -2, 4);
	lua_pop(l, 2);

	lua_pushcfunction(l, print);
	lua_setglobal(l, "print");
}

int luaLoadFile(lua_State* l, const char* filename, Item* item)
{
	char buf[256];
	snprintf(buf, sizeof(buf) - 1, "scripts/%s", filename);
	int fileLen;
	int offset = 0;
	Package* package = processPackageString(item->def->package, buf, &offset);
	void* data = readPackageFile(package, buf, &fileLen);

	char* buf2 = strdupf("@__%s__/%s", package->name, buf + offset);
	writeMessagef("running script '%s' on item %s %d\n", buf2 + 1, item->def->name, item->index);

	if (luaL_loadbuffer(l, data, fileLen, buf2))
	{
		free(buf2);
		free(data);
		if (scriptMode == SCRIPT_EXPORT)
			writeMessagef("%s\n", lua_tostring(l, -1));
		else
			errorf(lua_tostring(l, -1));
		return 1;
	}

	free(buf2);
	free(data);
	return 0;
}

int luaCallFunc(lua_State* l, int argc, int resc)
{
	if (lua_pcall(l, argc, resc, 1))
	{
		if (scriptMode == SCRIPT_EXPORT)
			writeMessagef("%s\n", lua_tostring(l, -1));
		else
			errorf(lua_tostring(l, -1));
		return 1;
	}

	return 0;
}
