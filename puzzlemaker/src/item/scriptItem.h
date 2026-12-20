#include "cglm/types.h"
#include "cjson.h"
#include "item/item.h"
#include "renderer/mesh.h"
#include "renderer/texture.h"
#include <lua/lua.h>

#define RESOURCE_TEXTURE 0
#define RESOURCE_MESH 1

typedef struct
{
	char type;
	char flags;
	const char* name;
	union
	{
		Texture* texture;
		Mesh* mesh;
	};
} ScriptItemResource;

typedef struct
{
	lua_State* l;
	vec3 bound1;
	vec3 bound2;
} ScriptItemData;

typedef struct
{
	const char* filename;
	ScriptItemResource* resources;
	vec3 bound1;
	vec3 bound2;
} ScriptItemDef;

void* loadScriptItemDef(cJSON* json, ItemDefinition* def);
void scriptItemInit(Item* item);
int scriptItemExport(Item* item);
void scriptItemRender(Item* item);
void scriptItemGetBoundingBox(Item* item, vec3 min, vec3 max);
void scriptItemSave(Item* item, cJSON* json); 
void scriptItemLoad(Item* item, cJSON* json); 
void scriptItemDelete(Item* item); 
