#include "cglm/types.h"
#include "cjson.h"
#include "jsonUtils.h"
#include "item/item.h"

typedef struct
{
	Texture material;
	Texture exportMaterial[6];
	const char* entity;
	vec3 minSize;
	vec3 maxSize;
	vec3 defaultSize;
  char editorFit;
  char fit;
} VolumeItemDef;

typedef struct
{
	vec3 size;
} VolumeItemData;

void* loadVolumeItemDef(cJSON* json, ItemDefinition* itemDef);
void volumeItemInit(Item* item);
int volumeItemExport(Item* item);
void volumeItemRender(Item* item);
void volumeItemSave(Item* item, cJSON* json);
void volumeItemLoad(Item* item, cJSON* json);
void volumeItemGetBoundingBox(Item* item, vec3 min, vec3 max);
void volumeItemDelete(Item* item);
