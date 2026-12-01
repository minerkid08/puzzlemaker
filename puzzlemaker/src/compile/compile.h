#pragma once

typedef struct
{
	char name[32];
	char cmd[512];
	int ignoreExitCode;
} CompileStep;

void startCompile();
void startCompileThread();

int getCompileStep();
int getCompileStepCount();
CompileStep** getCompileSteps();

void cancelCompile();
char compileFailed();
