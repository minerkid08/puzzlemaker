#include "cjson.h"
#include "dynList.h"
#include "error.h"
#include "item/entityItem.h"
#include "item/scriptItem.h"
#include "item/item.h"
#include "item/overlayItem.h"
#include "item/panel.h"
#include "item/volumeItem.h"
#include "jsonUtils.h"
#include "packages/package.h"
#include "ui/itemPanel.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ItemDefinition* definitions;
ItemGroup* groups;

__attribute__((constructor)) static void itemDefInit()
{
	definitions = dynList_new(0, sizeof(ItemDefinition));
	groups = dynList_new(0, sizeof(ItemGroup));
}

ItemDefinition* getItemDefinitions()
{
	return definitions;
}

ItemGroup* getItemGroups()
{
	return groups;
}

void itemLoaderEnd()
{
	dynList_trim((void**)&definitions);
	dynList_trim((void**)&groups);
}

void loadItemDefinitionFile(Package* package, const char* filename)
{
	char filenameBuf[64];

	strncpy(filenameBuf, filename, 64);
	for (int i = 0; i < strlen(filenameBuf); i++)
	{
		if (filenameBuf[i] == '.')
		{
			filenameBuf[i] = 0;
			break;
		}
	}
	const char* group = strdup(filenameBuf);

	snprintf(filenameBuf, 64, "items/%s", filename);
	printf("[item loader] loading file %s\n", filenameBuf);

	int res;
	initErrorStack(strdupf("__%s__/items/%s", package->name, filename), res);
	if (res)
		startErrorLoop();

	int len;
	char* data = readPackageFile(package, filenameBuf, &len);
	data[len] = 0;

	cJSON* json = cJSON_Parse(data);
	const char* err = cJSON_GetErrorPtr();

	if (err)
		jsonParseError(data, err, filenameBuf);

	free(data);

	int l = cJSON_GetArraySize(json);
	int listLen = dynList_size(definitions);
	dynList_resize((void**)&definitions, l + listLen);

	int groupCount = dynList_size(groups);
	dynList_resize((void**)&groups, groupCount + 1);

	ItemGroup* itemGroup = &groups[groupCount];
	itemGroup->name = group;
	itemGroup->size = l;
	itemGroup->startInd = listLen;

	int i = listLen;
	for (int j = 0; j < l; j++)
	{
		cJSON* item = jsonArrGetObject(json, j);
		ItemDefinition* def = &definitions[i++];
		def->group = group;
		def->package = package;

		if (cJSON_GetObjectItem(item, "id") == 0)
			errorf("bad type for id field in item __%s__/items/%s: index %d, expected string", package->baseName,
				   filename, j);

		def->id = jsonGetStrD(item, "id");
		def->name = jsonGetStrCD(item, "name", (char*)def->id);

		printf("[item loader] loading item '%s'\n", def->id);

		def->flags = 0;

		if (jsonGetBoolC(item, "noDefaultExport", 0))
			def->flags |= ITEM_FLAGS_NODEFAULTEXPORT;

		const char* type = jsonGetStr(item, "type");
		if (strcmp(type, "entity") == 0)
		{
			def->type = ITEM_TYPE_ENTITY;
			def->data = loadEntityItemDef(item, def);
		}
		else if (strcmp(type, "panel") == 0)
		{
			def->type = ITEM_TYPE_PANEL;
			def->data = loadPanelItemDef(item, def);
		}
		else if (strcmp(type, "volume") == 0)
		{
			def->type = ITEM_TYPE_VOLUME;
			def->data = loadVolumeItemDef(item, def);
		}
		else if (strcmp(type, "overlay") == 0)
		{
			def->type = ITEM_TYPE_OVERLAY;
			def->data = loadOverlayItemDef(item, def);
		}
		else if (strcmp(type, "script") == 0)
		{
			def->type = ITEM_TYPE_SCRIPT;
			def->data = loadScriptItemDef(item, def);
		}
		else
			errorf("invalid value for key type type");

		if (jsonGetBoolC(item, "deleteIntersectingVoxels", 0))
			def->flags |= ITEM_FLAGS_DELVOXELS;
		char d = (def->flags & ITEM_FLAGS_DELVOXELS) > 0;
		if (jsonGetBoolC(item, "deleteIntersectingVoxelsEditor", d))
			def->flags |= ITEM_FLAGS_DELVOXELSEDITOR;
		if (jsonGetBoolC(item, "genMissingVoxels", 1))
			def->flags |= ITEM_FLAGS_GENVOXELS;
		if (jsonGetBoolC(item, "requiresPaint", 0))
			def->flags |= ITEM_FLAGS_REQUIRES_PAINT;

		def->exportScript = jsonGetStrCD(item, "exportScript", 0);

		const char* rotRestrict = jsonGetStrC(item, "rotationRestriction", "");
		for (int i = 0; i < strlen(rotRestrict); i++)
		{
			switch (rotRestrict[i])
			{
			case 'x':
				def->flags ^= RESTRICT_X;
				break;
			case 'y':
				def->flags ^= RESTRICT_Y;
				break;
			case 'z':
				def->flags ^= RESTRICT_Z;
				break;
			}
		}

		cJSON* keyValues = jsonGetArrayC(item, "keyvalues");
		int len = cJSON_GetArraySize(keyValues);
		def->kvs = dynList_new(len, sizeof(ItemKvDef));

		for (int i = 0; i < len; i++)
		{
			cJSON* kv = jsonArrGetObject(keyValues, i);
			ItemKvDef* kvDef = &def->kvs[i];

			kvDef->name = jsonGetStrD(kv, "kv");
			kvDef->displayName = jsonGetStrCD(kv, "name", (char*)kvDef->name);

			const char* type = jsonGetStr(kv, "type");
			if (strcmp(type, "bool") == 0)
			{
				kvDef->type = TYPE_BOOL;
				kvDef->defaultValue.b = jsonGetBool(kv, "defaultValue");
			}
			if (strcmp(type, "float") == 0)
			{
				kvDef->type = TYPE_FLOAT;
				kvDef->defaultValue.f = jsonGetFloat(kv, "defaultValue");
			}
			if (strcmp(type, "int") == 0)
			{
				kvDef->type = TYPE_INT;
				kvDef->defaultValue.i = jsonGetInt(kv, "defaultValue");
			}
			if (strcmp(type, "string") == 0)
			{
				kvDef->type = TYPE_STRING;
				kvDef->defaultValue.s = jsonGetStrD(kv, "defaultValue");
			}
			if (strcmp(type, "item") == 0)
			{
				kvDef->type = TYPE_PICKER;
				kvDef->defaultValue.i = -1;
				V* v = malloc(sizeof(V));
				v->b = jsonGetBoolC(kv, "required", 0);
				kvDef->dropValues = v;
			}
			if (strcmp(type, "bitfield") == 0)
			{
				kvDef->type = TYPE_BITFIELD;
				kvDef->defaultValue.i = jsonGetInt(kv, "defaultValue");

				cJSON* options = jsonGetObject(kv, "options");
				cJSON* opt = options->child;
				int len = cJSON_GetArraySize(options);

				kvDef->dropNames = dynList_new(len, sizeof(char*));
				kvDef->dropValues = dynList_new(len, sizeof(V));
				int i = 0;
				while (1)
				{
					if (opt == 0)
						break;
					if (!cJSON_IsNumber(opt))
						errorf("bad type for kv value %d", i);
					kvDef->dropNames[i] = strdup(opt->string);
					kvDef->dropValues[i].i = opt->valueint;
					opt = opt->next;
					i++;
				}
				popStackFrame();
			}
			if (strcmp(type, "vec3") == 0)
			{
				kvDef->type = TYPE_VEC3;
				float* v = malloc(sizeof(vec3));
				jsonGetVec3(kv, "defaultValue", v);
				kvDef->defaultValue.v = v;
				const char* gizmo = jsonGetStrC(kv, "gizmo", 0);
				V* g = malloc(sizeof(V));
				g->i = GIZMO_NONE;
				if (gizmo)
				{
					if (strcmp(gizmo, "position") == 0)
						g->i = GIZMO_POS;
					if (strcmp(gizmo, "position-offset") == 0)
						g->i = GIZMO_POS_OFFSET;
					if (strcmp(gizmo, "angle") == 0)
						g->i = GIZMO_ANGLE;
					if (strcmp(gizmo, "angle-offset") == 0)
						g->i = GIZMO_ANGLE_OFFSET;
					if (strcmp(gizmo, "angle-offset-floor") == 0)
						g->i = GIZMO_ANGLE_OFFSET_FLOOR;
					if (strcmp(gizmo, "angle-offset-ceiling") == 0)
						g->i = GIZMO_ANGLE_OFFSET_CEILING;
				}
				kvDef->dropValues = g;
			}
			if (strcmp(type, "vec4") == 0)
			{
				kvDef->type = TYPE_VEC4;
				float* v = malloc(sizeof(vec4));
				jsonGetVec4(kv, "defaultValue", v);
				kvDef->defaultValue.v = v;
			}
			if (strcmp(type, "color3") == 0)
			{
				kvDef->type = TYPE_COLOR3;
				float* v = malloc(sizeof(vec3));
				jsonGetVec3(kv, "defaultValue", v);
				v[0] /= 255;
				v[1] /= 255;
				v[2] /= 255;
				kvDef->defaultValue.v = v;
			}
			if (strcmp(type, "color4") == 0)
			{
				kvDef->type = TYPE_COLOR4;
				float* v = malloc(sizeof(vec4));
				jsonGetVec4(kv, "defaultValue", v);
				v[0] /= 255;
				v[1] /= 255;
				v[2] /= 255;
				v[3] /= 255;
				kvDef->defaultValue.v = v;
			}
			if (strcmp(type, "drop-string") == 0)
			{
				kvDef->type = TYPE_STRING | TYPE_DROPDOWN;
				kvDef->defaultValue.i = jsonGetInt(kv, "defaultValue");
				cJSON* options = jsonGetObject(kv, "options");
				cJSON* opt = options->child;
				int len = cJSON_GetArraySize(options);

				kvDef->dropNames = dynList_new(len, sizeof(char*));
				kvDef->dropValues = dynList_new(len, sizeof(V));
				int i = 0;
				while (1)
				{
					if (opt == 0)
						break;
					if (!cJSON_IsString(opt))
						errorf("bad type for kv value %d", i);
					kvDef->dropNames[i] = strdup(opt->string);
					kvDef->dropValues[i].s = strdup(opt->valuestring);
					opt = opt->next;
					i++;
				}
				popStackFrame();
			}
			if (strcmp(type, "drop-int") == 0)
			{
				kvDef->type = TYPE_INT | TYPE_DROPDOWN;
				kvDef->defaultValue.i = jsonGetInt(kv, "defaultValue");
				cJSON* options = jsonGetObject(kv, "options");
				cJSON* opt = options->child;
				int len = cJSON_GetArraySize(options);

				kvDef->dropNames = dynList_new(len, sizeof(char*));
				kvDef->dropValues = dynList_new(len, sizeof(V));
				int i = 0;
				while (1)
				{
					if (opt == 0)
						break;
					if (!cJSON_IsNumber(opt))
						errorf("bad type for kv value %d", i);
					kvDef->dropNames[i] = strdup(opt->string);
					kvDef->dropValues[i].i = opt->valuedouble;
					opt = opt->next;
					i++;
				}
				popStackFrame();
			}

			if (def->type == ITEM_TYPE_ENTITY)
			{
				EntityItemDef* entDef = def->data;
				if (entDef->instanceName)
					kvDef->type |= TYPE_INSTANCE;
			}
			popStackFrame();
		}
		if (len > 0)
			popStackFrame();

		cJSON* inputs = jsonGetArrayC(item, "inputs");
		if (inputs == 0)
			def->inputs = dynList_new(0, sizeof(InputDef));
		else
		{
			len = cJSON_GetArraySize(inputs);
			def->inputs = dynList_new(len, sizeof(InputDef));
			for (int i = 0; i < len; i++)
			{
				cJSON* input = jsonArrGetObject(inputs, i);
				InputDef* inputDef = &def->inputs[i];

				inputDef->name = jsonGetStrD(input, "name");
				inputDef->trueInput = jsonGetStrD(input, "trueInput");
				inputDef->falseInput = jsonGetStrCD(input, "falseInput", 0);
				inputDef->trueArg = jsonGetStrCD(input, "trueArg", 0);
				inputDef->falseArg = jsonGetStrCD(input, "falseArg", 0);
				popStackFrame();
			}
			popStackFrame();
		}

		cJSON* outputs = jsonGetArrayC(item, "outputs");
		if (outputs == 0)
			def->outputs = dynList_new(0, sizeof(OutputDef));
		else
		{
			len = cJSON_GetArraySize(outputs);
			def->outputs = dynList_new(len, sizeof(OutputDef));
			for (int i = 0; i < len; i++)
			{
				cJSON* output = jsonArrGetObject(outputs, i);
				OutputDef* outputDef = &def->outputs[i];

				outputDef->name = jsonGetStrD(output, "name");
				outputDef->trueOutput = jsonGetStrD(output, "trueOutput");
				outputDef->falseOutput = jsonGetStrCD(output, "falseOutput", 0);
				popStackFrame();
			}
			popStackFrame();
		}

		cJSON* staticKvs = jsonGetObjectC(item, "statickvs");
		len = cJSON_GetArraySize(staticKvs);

		def->staticKvs = dynList_new(len, sizeof(char*));
		if (staticKvs)
		{
			cJSON* kv = staticKvs->child;
			int i = 0;
			while (1)
			{
				if (kv == 0)
					break;
				if (!cJSON_IsString(kv))
					errorf("bad type for static kv value %d", i);
				int l = strlen(kv->string) + strlen(kv->valuestring) + 7;
				def->staticKvs[i] = malloc(l);
				snprintf(def->staticKvs[i], l, "\"%s\" \"%s\"", kv->string, kv->valuestring);
				kv = kv->next;
				i++;
			}
			popStackFrame();
		}

		cJSON* lights = jsonGetArrayC(item, "lights");
		if (lights == 0)
			def->lights = dynList_new(0, sizeof(Light));
		else
		{
			len = cJSON_GetArraySize(lights);
			def->lights = dynList_new(len, sizeof(Light));
			for (int i = 0; i < len; i++)
			{
				cJSON* light = jsonArrGetObject(lights, i);
				Light* lightDef = &def->lights[i];

				jsonGetVec3(light, "position", lightDef->position);
				jsonGetVec3(light, "ambient", lightDef->ambient);
				jsonGetVec3(light, "diffuse", lightDef->diffuse);
				jsonGetVec3(light, "specular", lightDef->specular);
				lightDef->constant = jsonGetFloat(light, "constant");
				lightDef->linear = jsonGetFloat(light, "linear");
				lightDef->quadratic = jsonGetFloat(light, "quadratic");
				const char* t = jsonGetStr(light, "type");
				if (strcmp(t, "point") == 0)
				{
					lightDef->cutoff = 0;
				}
				else if (strcmp(t, "spot") == 0)
				{
					lightDef->cutoff = jsonGetFloat(light, "cutoff");
					lightDef->shadowMapIndex = jsonGetBoolC(light, "shadowed", 0);
					if (lightDef->shadowMapIndex)
						def->flags |= ITEM_FLAGS_SHADOWEDLIGHTS;
					vec3 rotation;
					jsonGetVec3(light, "rotation", rotation);
					lightDef->dirX = rotation[0];
					lightDef->dirY = rotation[1];
					lightDef->dirZ = rotation[2];
				}
				else
					errorf("bad type for light\n");
				popStackFrame();
			}
			popStackFrame();
		}

		const char* snapMode = jsonGetStrC(item, "snapMode", 0);
		if (snapMode)
		{
			if (strcmp(snapMode, "corner") == 0)
				def->flags |= SNAP_CORNER;
			if (strcmp(snapMode, "center") == 0)
				def->flags |= SNAP_CENTER;
			if (strcmp(snapMode, "mini-corner") == 0)
				def->flags |= SNAP_MINI_CORNER;
			if (strcmp(snapMode, "mini-center") == 0)
				def->flags |= SNAP_MINI_CENTER;
		}
		else
			def->flags |= SNAP_CORNER;
		popStackFrame();
	}
	cJSON_Delete(json);
	endStackTrace();
}
