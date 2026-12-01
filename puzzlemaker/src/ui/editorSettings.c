#include "camera.h"
#include "cjson.h"
#include "compile/compile.h"
#include "compile/compileThread.h"
#include "dynList.h"
#include "settings.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS

#include "cimgui.h"

static bool open = 0;
extern ImVec2 zero;
extern char queueThemeUpdate;

extern CompileStatus compileStatus;

static char p2ce[512];
static char bin[512];
static char maps[512];

void copyString(char* dest, const char* src)
{
	int l = strlen(src);
	int j = 0;
	for (int i = 0; i < l; i++)
	{
		char c = src[i];
		if (c == ' ')
			dest[j++] = '%';
		dest[j++] = c;
	}
	dest[j] = 0;
}

void copyString2(char* dest, const char* src)
{
	int l = strlen(src);
	int j = 0;
	for (int i = 0; i < l; i++)
	{
		char c = src[i];
		if (c == '%')
		{
			i++;
			c = src[i];
		}
		dest[j++] = c;
	}
	dest[j] = 0;
}

void loadCompileSettings()
{
	copyString2(p2ce, compileStatus.p2ce);
	copyString2(bin, compileStatus.bin);
	copyString2(maps, compileStatus.maps);
}

void saveCompileSteps()
{
	cJSON* json = cJSON_CreateObject();
	cJSON* steps = cJSON_AddArrayToObject(json, "steps");

	CompileStep** compileSteps = getCompileSteps();
	for (int i = 1; i < compileStatus.stepCount; i++)
	{
		cJSON* stepJson = cJSON_CreateObject();
		cJSON_AddItemToArray(steps, stepJson);
		CompileStep* step = compileSteps[i];

		cJSON_AddStringToObject(stepJson, "name", step->name);
		cJSON_AddStringToObject(stepJson, "cmd", step->cmd);
		cJSON_AddBoolToObject(stepJson, "ignoreExitCode", step->ignoreExitCode);
	}

	cJSON_AddStringToObject(json, "maps", compileStatus.maps);
	cJSON_AddStringToObject(json, "p2ce", compileStatus.p2ce);
	cJSON_AddStringToObject(json, "bin", compileStatus.bin);

	FILE* file = fopen("compileSteps.json", "wb");
	char* data = cJSON_Print(json);
	int len = strlen(data);
	fwrite(data, 1, len, file);
	fclose(file);
	free(data);
	cJSON_Delete(json);
}

void openEditorSettingsUi()
{
	open = 1;
}

void dropTarget(int i)
{
	ImVec2 size = {.x = igGetContentRegionAvail().x, .y = 6.0f};
	igPushID_Int(i);
	igDummy(size);
	if (igBeginDragDropTarget())
	{
		const ImGuiPayload* drop = igAcceptDragDropPayload("COMPILE_STEP", 0);
		if (drop)
		{
			CompileStep** steps = compileStatus.compileSteps;
			int start = *(int*)drop->Data;
			int end = i;
			int dir = end - start;
			CompileStep* step = steps[start];
			if (dir != 0)
			{
				if (dir > 0)
				{
					for (int j = start; j < end; j++)
						steps[j] = steps[j + 1];
				}
				else
				{
					end++;
					for (int j = start; j > end; j--)
						steps[j] = steps[j - 1];
				}
				steps[end] = step;
			}
		}

		igEndDragDropTarget();
	}
	igPopID();
}

void renderEditorSettingsUi()
{
	if (open == 0)
		return;

	igBegin("Editor Settings", &open, ImGuiWindowFlags_NoDocking);

	igInputFloat("Move Speed", &editorSettings.moveSpeed, 0.25, 1, "%.2f", 0);
	igInputFloat("Boost Speed", &editorSettings.boostSpeed, 0.25, 1, "%.2f", 0);
	igInputFloat("Look Sensitivity (arrow)", &editorSettings.arrowSens, 0.25, 1, "%.2f", 0);
	igInputFloat("Orbit Sensitivity", &editorSettings.orbitSens, 0.25, 1, "%.2f", 0);
	igInputFloat("Pan Sensitivity", &editorSettings.panSens, 0.25, 1, "%.2f", 0);
	igCheckbox("Capture Mouse on Pan", (bool*)&editorSettings.lockMouseOnPan);
	if (igInputFloat("Fov", &editorSettings.fov, 1, 1, "%.2f", 0))
		initCamera();
	igInputFloat("Rotation Snap", &editorSettings.rotSnap, 1, 1, "%.2f", 0);
	igInputFloat("Angle Gizmo Length", &editorSettings.gizmoLen, 0.25f, 1, "%.2f", 0);

	if (igBeginCombo("Editor Theme", editorSettings.theme, 0))
	{
		int len = dynList_size(editorSettings.themeList);
		for (int i = 0; i < len; i++)
		{
			char selected = (editorSettings.themeList[i] == editorSettings.theme);
			if (igSelectable_Bool(editorSettings.themeList[i], selected, 0, zero))
				editorSettings.theme = editorSettings.themeList[i];
			if (selected)
				igSetItemDefaultFocus();
		}
		igEndCombo();
	}
	igSameLine(0, -1);
	igTextDisabled("(Requires Restart)");

	if (igTreeNodeEx_Str("Compile Config", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (igInputText("Game Path", p2ce, 512, 0, 0, 0))
			copyString(compileStatus.p2ce, p2ce);
		if (igInputText("Binary Path", bin, 512, 0, 0, 0))
			copyString(compileStatus.bin, bin);
		if (igInputText("Maps Path", maps, 512, 0, 0, 0))
			copyString(compileStatus.maps, maps);

		CompileStep** steps = getCompileSteps();

		if (igButton("Add", zero))
		{
			compileStatus.stepCount++;
			dynList_resize((void**)&compileStatus.compileSteps, compileStatus.stepCount + 2);

			steps = compileStatus.compileSteps;

			int i = compileStatus.stepCount - 1;
			steps[i + 1] = steps[i];
			steps[i] = malloc(sizeof(CompileStep));
			strcpy(steps[i]->name, "New Step");
			steps[i]->cmd[0] = 0;
			steps[i]->ignoreExitCode = 0;
		}

		dropTarget(0);
		for (int i = 1; i < compileStatus.stepCount; i++)
		{
			CompileStep* step = steps[i];
			int flags = ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_OpenOnArrow;
			char open = igTreeNodeEx_Ptr(step, flags, step->name);

			if (igBeginDragDropSource(0))
			{
				igSetDragDropPayload("COMPILE_STEP", &i, sizeof(int), 0);
				igEndDragDropSource();
			}

			if (open)
			{
				if (igButton("Remove", zero))
				{
					free(step);
					for (long long j = i; j < compileStatus.stepCount; j++)
						steps[j] = steps[j + 1];
					compileStatus.stepCount--;
					dynList_resize((void**)&steps, compileStatus.stepCount + 2);
				}
				igInputText("Name", step->name, 32, 0, 0, 0);
				igInputText("Command", step->cmd, 512, 0, 0, 0);
				igCheckbox("Ignore Exit Code", (bool*)&step->ignoreExitCode);
				igTreePop();
			}
			dropTarget(i);
		}

		if (igButton("save", zero))
			saveCompileSteps();

		igTreePop();
	}

	igEnd();
}
