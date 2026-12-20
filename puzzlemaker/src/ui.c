#include "camera.h"
#include "grab.h"
#include "mapsettings.h"
#include "renderer/framebuffer.h"
#include "renderer/texture.h"
#include "selection.h"
#include "ui/fileBrowser.h"
#include "voxel/voxelModification.h"
#include <math.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#define CIMGUI_USE_OPENGL3
#define CIMGUI_USE_GLFW
#include "compile/compile.h"
#include "save.h"
#include "ui/itemPanel.h"
#include <GLFW/glfw3.h>
#include <cimgui.h>
#include <cimgui_impl.h>

static ImGuiContext* ctx;
static ImGuiIO* io;

float uiScale = 1.0f;

char queueCompile = 0;
extern char lighting;
extern char wireframe;
ImVec2 zero;
extern GLFWwindow* window;

unsigned int iconTexture = 0;

int popupOpen = 0;

char queueThemeUpdate = 0;
void loadImguiTheme();
void unloadImguiTheme();

void initUi(GLFWwindow* window)
{
	iconTexture = loadTexture(0, "icons.png", 0);

	zero.x = 0;
	zero.y = 0;

	ctx = igCreateContext(0);
	io = igGetIO_Nil();
	io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io->ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	igStyleColorsDark(0);
	loadImguiTheme();

	ImGuiStyle* style = igGetStyle();
	// ImGuiStyle_ScaleAllSizes(style, uiScale);

	const char* glslVersion = "#version 330 core";
	ImGui_ImplGlfw_InitForOpenGL(window, 1);
	ImGui_ImplOpenGL3_Init(glslVersion);
}

void uiNewFrame()
{
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	igNewFrame();

	static int dockspaceFlags = ImGuiDockNodeFlags_None;
	int windowFlags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;

	const ImGuiViewport* viewport = igGetMainViewport();
	ImVec2 zero;
	zero.x = 0;
	zero.y = 0;
	igSetNextWindowPos(viewport->WorkPos, 0.0, zero);
	igSetNextWindowSize(viewport->WorkSize, 0.0);
	igSetNextWindowViewport(viewport->ID);

	igPushStyleVar_Float(ImGuiStyleVar_WindowRounding, 0.0f);
	igPushStyleVar_Float(ImGuiStyleVar_WindowBorderSize, 0.0f);

	windowFlags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
				   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

	igBegin("dockspace", 0, windowFlags);
	igPopStyleVar(2);

	ImGuiIO* io = igGetIO_Nil();
	if (io->ConfigFlags & ImGuiConfigFlags_DockingEnable)
	{
		ImGuiID dockspace_id = igGetID_Str("dockspace");
		igDockSpace(dockspace_id, zero, dockspaceFlags, 0);
	}
}

void uiEndFrame()
{
	igEnd();
	ImGuiIO* io = igGetIO_Nil();

	igRender();
	ImGui_ImplOpenGL3_RenderDrawData(igGetDrawData());
	if (io->ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
	{
		GLFWwindow* ctx = glfwGetCurrentContext();
		igUpdatePlatformWindows();
		igRenderPlatformWindowsDefault(0, 0);
		glfwMakeContextCurrent(ctx);
	}

	if (queueThemeUpdate)
	{
		unloadImguiTheme();
		loadImguiTheme();
		queueThemeUpdate = 0;
	}
}

extern char viewportHovered;

extern unsigned int mouseOffsetX;
extern unsigned int mouseOffsetY;

extern int width;
extern int height;

#define MODE_NONE 0
#define MODE_ORBIT 1
#define MODE_PAN 2
#define MODE_SELECT 3
#define MODE_GRAB 4
#define MODE_ROTATE 5

extern int mouseMode;
char hideContextMenu;

void uiViewport(FrameBuffer* framebuffer)
{
	igBegin("Viewport", 0, 0);
	viewportHovered = igIsWindowHovered(0);
	ImVec2 viewportPanelSize = igGetContentRegionAvail();

	char drawImage = 1;
	if (framebuffer->width != viewportPanelSize.x || framebuffer->height != viewportPanelSize.y)
	{
		drawImage = 0;
		aspect = viewportPanelSize.x / viewportPanelSize.y;
		width = viewportPanelSize.x;
		height = viewportPanelSize.y;
		initCamera();
		framebufferResize(framebuffer, viewportPanelSize.x, viewportPanelSize.y);
	}

	ImVec2 screenPos = igGetCursorScreenPos();
	mouseOffsetX = screenPos.x;
	mouseOffsetY = screenPos.y;

	ImVec2 a;
	a.x = 0;
	a.y = 1;
	ImVec2 b;
	b.x = 1;
	b.y = 0;

	ImTextureRef* ref = ImTextureRef_ImTextureRef_TextureID(framebuffer->color);

	if (drawImage)
		igImage(*ref, viewportPanelSize, a, b);

	if (igBeginPopupContextWindow("context", 0))
	{
		if (hideContextMenu)
		{
			hideContextMenu = 0;
			igCloseCurrentPopup();
		}
		if (selection.type == SELECTION_NONE)
		{
			igCloseCurrentPopup();
			goto contextEnd;
		}

		if (selection.type == SELECTION_ITEM || selection.type == SELECTION_ANTLINE)
		{
			if (igMenuItem_Bool("Grab", 0, 0, 1))
				mouseMode = MODE_GRAB;
			igSameLine(0, -1);
			igTextDisabled("(g)");
			if (igMenuItem_Bool("Grab Rotate", 0, 0, 1))
			{
				mouseMode = MODE_ROTATE;
				double x;
				double y;
				glfwGetCursorPos(window, &x, &y);
				x = floor(x) - mouseOffsetX;
				startRotate(x);
			}
			igSameLine(0, -1);
			igTextDisabled("(f)");
			if (igMenuItem_Bool("Rotate 90", 0, 0, 1))
				rotateSelection(90);
			igSameLine(0, -1);
			igTextDisabled("(q)");
			if (igMenuItem_Bool("Rotate -90", 0, 0, 1))
				rotateSelection(-90);
			igSameLine(0, -1);
			igTextDisabled("(e)");
			if (selection.type == SELECTION_ANTLINE)
			{
				if (igMenuItem_Bool("Extend", 0, 0, 1))
					rotateSelection(-90);
				igSameLine(0, -1);
				igTextDisabled("(2)");
				if (igMenuItem_Bool("Retract", 0, 0, 1))
					rotateSelection(-90);
				igSameLine(0, -1);
				igTextDisabled("(3)");
			}
			goto contextEnd;
		}

		if (selection.type == SELECTION_VOXEL)
		{
			if (igMenuItem_Bool("Push", 0, 0, 1))
				voxelPush();
			igSameLine(0, -1);
			igTextDisabled("(2)");
			if (igMenuItem_Bool("Pop", 0, 0, 1))
				voxelPull();
			igSameLine(0, -1);
			igTextDisabled("(3)");
			if (igMenuItem_Bool("Toggle Portal", 0, 0, 1))
				voxelTogglePortal();
			igSameLine(0, -1);
			igTextDisabled("(r)");
			if (igMenuItem_Bool("Next Variant", 0, 0, 1))
				voxelTogglePortal();
			igSameLine(0, -1);
			igTextDisabled("(z)");
		}

	contextEnd:
		igEndPopup();
	}

	igEnd();
}

static char newMapPopup = 0;
extern char running;
extern char errorActive;

void uiMenuBar()
{
	ImVec2 zero;
	zero.x = 0;
	zero.y = 0;
	igBeginMenuBar();
	if (igBeginMenu("File", 1))
	{
		if (igMenuItem_Bool("New", 0, 0, 1))
			newMapPopup = 1;
		if (igMenuItem_Bool("Save", 0, 0, 1))
			fileBrowserSave();
		if (igMenuItem_Bool("Save As", 0, 0, 1))
			fileBrowserOpen(MODE_SAVE);
		if (igMenuItem_Bool("Load", 0, 0, 1))
			fileBrowserOpen(MODE_LOAD);
		igEndMenu();
	}
	if (igBeginMenu("Map", 1))
	{
		if (igMenuItem_Bool("Compile", 0, 0, 1))
		{
			if (mapSettings.name[0] == 0)
				fileBrowserOpen(MODE_SAVE | QUEUE_COMPILE);
			else
				queueCompile = 1;
		}
		if (igMenuItem_Bool("Map Settings", 0, 0, 1))
			openMapSettingsUi();
		igEndMenu();
	}
	if (igBeginMenu("Window", 1))
	{
		if (igMenuItem_Bool("Editor Settings", 0, 0, 1))
			openEditorSettingsUi();
		if (igMenuItem_Bool("Package Manager", 0, 0, 1))
			openPackageManager();
		if (igMenuItem_Bool("Debug", 0, 0, 1))
			openItemDebug();
		if (igMenuItem_Bool("Keybinds", 0, 0, 1))
			openKeybindsPanel();
		igEndMenu();
	}
	if (igBeginMenu("Render", 1))
	{
		if (igMenuItem_Bool("Lighting Preview", 0, lighting, 1))
			lighting = !lighting;
		if (igMenuItem_Bool("Wireframe", 0, wireframe, 1))
			wireframe = !wireframe;
		igEndMenu();
	}
	igSeparator();
	igText("%s", mapSettings.name);

	if (queueCompile)
	{
		queueCompile = 0;
		startCompile();
	}

	if (newMapPopup)
	{
		igOpenPopup_Str("New Map", 0);
		newMapPopup = 0;
	}

	if (igBeginPopupModal("New Map", 0, 0))
	{
		igText("You are going to clear the current map");
		igText("Are you sure?");
		if (igButton("Yes", zero))
		{
			resetMap();
			igCloseCurrentPopup();
		}
		igSameLine(0, -1);
		if (igButton("No", zero))
			igCloseCurrentPopup();
		igEndPopup();
	}

	updateCompilePopup();
	renderErrorPopup();
	igEndMenuBar();

	renderKeybinds();
	renderMapSettingsUi();
	renderEditorSettingsUi();
	if (running && errorActive == 0)
		packageManagerRender();
}
