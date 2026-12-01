#include "cjson.h"
#include "compile/compile.h"
#include "compileThread.h"
#include "dynList.h"
#include "error.h"
#include "jsonUtils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern CompileStatus compileStatus;

void loadTaskList()
{
	int res;
	initErrorStackD("compileSteps.json", res);
	if (res)
		startErrorLoop();

	FILE* file = fopen("compileSteps.json", "rb");
	if (file == 0)
		errorf("file not found");

	fseek(file, 0, SEEK_END);
	unsigned long long len = ftell(file);
	fseek(file, 0, SEEK_SET);

	char* data = malloc(len + 1);

	fread(data, 1, len, file);
	data[len] = 0;

	cJSON* json = cJSON_Parse(data);
	if (json == 0)
		jsonParseError(data, cJSON_GetErrorPtr(), "compileSteps.json");

	free(data);
	cJSON* steps = jsonGetArray(json, "steps");

	compileStatus.stepCount = cJSON_GetArraySize(steps);
	compileStatus.compileSteps = dynList_new(compileStatus.stepCount + 2, sizeof(CompileStep));
	compileStatus.compileSteps[0] = malloc(sizeof(CompileStep));
	for (int i = 0; i < compileStatus.stepCount; i++)
	{
		cJSON* item = jsonArrGetObject(steps, i);
		CompileStep* step = malloc(sizeof(CompileStep));
		compileStatus.compileSteps[i + 1] = step;
		const char* c = jsonGetStr(item, "name");
		strcpy(step->name, c);
		c = jsonGetStr(item, "cmd");
		strcpy(step->cmd, c);
		step->ignoreExitCode = jsonGetBoolC(item, "ignoreExitCode", 0);
		popStackFrame();
	}
	popStackFrame();

	const char* c = jsonGetStr(json, "p2ce");
	strcpy(compileStatus.p2ce, c);
	c = jsonGetStr(json, "bin");
	strcpy(compileStatus.bin, c);
	c = jsonGetStr(json, "maps");
	strcpy(compileStatus.maps, c);

	loadCompileSettings();

	compileStatus.stepCount++;
	CompileStep* step = malloc(sizeof(CompileStep));
	compileStatus.compileSteps[compileStatus.stepCount] = step;
	strcpy(step->name, "done");

	step = compileStatus.compileSteps[0];
	strcpy(step->name, "generate vmf");

	cJSON_Delete(json);

	int j = 0;
	for (int i = 0; i < strlen(compileStatus.p2ce); i++)
	{
		if (compileStatus.p2ce[i] == '%')
			continue;
		compileStatus.workingDir[j] = compileStatus.p2ce[i];
		j++;
	}
	compileStatus.workingDir[j] = 0;

	endStackTrace();
}
