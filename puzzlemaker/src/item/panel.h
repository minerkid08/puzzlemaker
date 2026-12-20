#pragma once

#include "item/item.h"
#include "renderer/texture.h"

#include <cglm/cglm.h>
#include <cjson.h>

#define PANEL_ITEM_ID_TOP 0
#define PANEL_ITEM_ID_BOTTOM 1
#define PANEL_ITEM_ID_LEFT 2
#define PANEL_ITEM_ID_RIGHT 3

#define PANEL_ITEM_ID_TOP_LEFT 4
#define PANEL_ITEM_ID_TOP_RIGHT 5
#define PANEL_ITEM_ID_BOTTOM_LEFT 6
#define PANEL_ITEM_ID_BOTTOM_RIGHT 7

typedef struct
{
	mat4 transform;
	mat4 editorTransform;
	const char* model;
	Mesh* mesh;
	int id;
	vec3 pos;
	vec3 rot;
	vec3 editorPos;
	vec3 editorRot;
} Prop;

typedef struct
{
	float uStart;
	float uEnd;
	float vStart;
	float vEnd;
	float tileWidth;
	float tileHeight;
} Slice9Data;

typedef struct
{
	union {
		Texture editorTexture;
		Slice9Data slice9;
	};
	Texture texture;
	float minSize;
	float maxSize;
} PanelItemDef;

typedef struct
{
	PanelItemDef items[8];
	Prop* props;

	Texture editorCenterTexture;
	Texture centerTexture;
	Texture zTexture;

	int exportThickness;
	const char* classname;

	Slice9Data slice9Data;

	vec2 minSize;
	vec2 maxSize;
	vec2 defaultSize;
	char horizTile;
	char vertTile;
	char slice9;
} PanelDefData;

typedef struct
{
	vec2 size;
	ivec2 tile;
} PanelData;

void* loadPanelItemDef(cJSON* json, ItemDefinition* def);
void panelItemInit(Item* item);
int panelItemExport(Item* item);
void panelItemRender(Item* item);
void panelItemSave(Item* item, cJSON* json);
void panelItemLoad(Item* item, cJSON* json);
void panelItemGetBoundingBox(Item* item, vec3 min, vec3 max);
void panelItemDelete(Item* item);
