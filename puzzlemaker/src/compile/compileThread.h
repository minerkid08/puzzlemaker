#pragma once
#include "compile/compile.h"

typedef struct
{
	int stepCount;
	int currentStep;
	CompileStep** compileSteps;
	char p2ce[512];
	char bin[512];
	char maps[512];
	char curPath[512];
	char curPathProc[512];
	char buf[256];
  char workingDir[512];
	char failed;
	char compileActive;
} CompileStatus;

void startCompileThread();
void loadTaskList();

void resumeCompileThread();
void loadCompileSettings();
