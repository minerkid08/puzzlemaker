#include "camera.h"
#include "compile/compile.h"
#include "compile/compileThread.h"
#include "dynList.h"
#include "settings.h"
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

void loadCompileSettings()
{
	for (int i = 0; i < strlen(compileStatus.p2ce); i++)
	{
		char c = compileStatus.p2ce[i];
		if (c == '%')
			i++;
		c = compileStatus.p2ce[i];
		p2ce[i] = c;
		p2ce[i + 1] = 0;
	}

	for (int i = 0; i < strlen(compileStatus.bin); i++)
	{
		char c = compileStatus.bin[i];
		if (c == '%')
			i++;
		c = compileStatus.bin[i];
		bin[i] = c;
		bin[i + 1] = 0;
	}

	for (int i = 0; i < strlen(compileStatus.maps); i++)
	{
		char c = compileStatus.maps[i];
		if (c == '%')
			i++;
		c = compileStatus.maps[i];
		maps[i] = c;
		maps[i + 1] = 0;
	}
}

void openEditorSettingsUi()
{
	open = 1;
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

	if (igTreeNodeEx_Str("Compile Steps", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_DefaultOpen))
	{
		igInputText("Game Path", compileStatus.p2ce, 512, 0, 0, 0);
		igInputText("Binary Path", compileStatus.bin, 512, 0, 0, 0);
		igInputText("Maps Path", compileStatus.maps, 512, 0, 0, 0);

		CompileStep* steps = getCompileSteps();
		for (int i = 1; i < compileStatus.stepCount; i++)
		{
			CompileStep* step = &steps[i];
			igPushID_Int(i);
			if (igTreeNode_Str(step->name))
			{
				igInputText("Name", step->name, 32, 0, 0, 0);
				igInputText("Command", step->cmd, 512, 0, 0, 0);
				igCheckbox("Ignore Exit Code", (bool*)&step->ignoreExitCode);
				igTreePop();
			}
			igPopID();
		}

		igTreePop();
	}

	igEnd();
}
