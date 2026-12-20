#pragma once

#include "setjmp.h"
#include <string.h>

extern jmp_buf jmpPoint;

#define initErrorStack(initalFrame, res)                                                                               \
	_initErrorStack(initalFrame);                                                                                      \
	res = setjmp(jmpPoint)

#define initErrorStackD(initalFrame, res)                                                                               \
	_initErrorStack(strdup(initalFrame));                                                                                      \
	res = setjmp(jmpPoint)

typedef struct
{
	char* message;
	int type;
} StackFrame;

extern void (*errorFunc)();

void _initErrorStack(char* initalFrame);
void pushStackFrame(const char* name);
void pushStackFrameRaw(const char* name);
void popStackFrame();
void errorf(const char* name, ...);
const char* getError();
void setError(const char* err);
StackFrame* getStackTrace();
void clearError();
void endStackTrace();

void startErrorLoop();
void openErrorPopup();
