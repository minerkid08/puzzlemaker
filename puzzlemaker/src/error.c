#include "error.h"
#include "dynList.h"
#include "setjmp.h"
#include "utils.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

jmp_buf jmpPoint;
static char jmpActive = 0;

static StackFrame* stackTrace;
static const char* error = 0;

void (*errorFunc)();

__attribute__((constructor)) static void errorInit()
{
	stackTrace = dynList_newR(0, 10, sizeof(StackFrame));
}

void _initErrorStack(char* initalFrame)
{
	int len = dynList_size(stackTrace);
	for (int i = 0; i < len; i++)
		free(stackTrace[i].message);
	dynList_resize((void**)&stackTrace, 1);
	stackTrace[0].message = initalFrame;
	stackTrace[0].type = 0;
	jmpActive = 1;
}

void pushStackFrameRaw(const char* name)
{
	int len = dynList_size(stackTrace);
	dynList_resize((void**)&stackTrace, len + 1);
	stackTrace[len].message = strdup(name);
	stackTrace[len].type = 1;
}

void pushStackFrame(const char* name)
{
	int len = dynList_size(stackTrace);
	dynList_resize((void**)&stackTrace, len + 1);
	stackTrace[len].message = strdup(name);
	stackTrace[len].type = 0;
}

void popStackFrame()
{
	int len = dynList_size(stackTrace);
	assert(len > 0);
	free(stackTrace[len - 1].message);
	dynList_resize((void**)&stackTrace, len - 1);
}

void errorf(const char* fmt, ...)
{
	va_list va;
	va_start(va, fmt);
	error = vstrdupf(fmt, va);
	printf("error: %s\n", error);
	int len = dynList_size(stackTrace);
	for (int i = 0; i < len; i++)
		printf("in %s\n", stackTrace[i].message);
	if (jmpActive)
	{
		jmpActive = 0;
		longjmp(jmpPoint, 1);
	}
	else
		openErrorPopup();
}

const char* getError()
{
	return error;
}

void setError(const char* err)
{
	error = strdup(err);
}

StackFrame* getStackTrace()
{
	return stackTrace;
}

void clearError()
{
	if (error)
		free((char*)error);
	error = 0;
	jmpActive = 0;
}

void endStackTrace()
{
	jmpActive = 0;
	int len = dynList_size(stackTrace);
	for (int i = 0; i < len; i++)
		free(stackTrace[i].message);
	dynList_resize((void**)&stackTrace, 0);
}
