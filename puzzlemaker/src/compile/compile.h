#pragma once

typedef struct
{
	const char* name;
	const char* cmd;
	int ignoreExitCode;
} CompileStep;

void startCompile();
void startCompileThread();

int getCompileStep();
int getCompileStepCount();
CompileStep* getCompileSteps();

void cancelCompile();
char compileFailed();
