#include <signal.h>
#include <sys/stat.h>
#ifdef linux

#include "compileThread.h"
#include "dynList.h"
#include "export/export.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

void processString(const char* str, char* out);

#define pipeRead pipefd[0]
#define pipeWrite pipefd[1]

static int pipefd[2];
static pthread_t thread;

static char buf[512];

extern CompileStatus compileStatus;
static pid_t pid = 0;

int runCmd(char* cmd, int ignoreExitCode)
{
	processString(cmd, buf);

	printf("%s\n", buf);

	int stdoutPipe[2];
	if (pipe(stdoutPipe) == -1)
		perror("pipe");
	int stdoutRead = stdoutPipe[0];
	int stdoutWrite = stdoutPipe[1];

	pid = fork();

	if (pid < 0)
	{
		perror("fork");
		return 1;
	}
	else if (pid == 0)
	{
		dup2(stdoutWrite, STDOUT_FILENO);
		close(stdoutRead);

		// Child process

		int arglen = strlen(buf);

		char** data = dynList_new(1, sizeof(char*));

		data[0] = buf;
		int j = 0;
		for (int i = 0; i < arglen; i++)
		{
			buf[j] = buf[i];
			if (buf[i] == '%')
			{
				buf[j] = ' ';
				i++;
				j++;
				continue;
			}
			if (buf[i] == ' ')
			{
				buf[j] = '\0';
				int l = dynList_size(data);
				dynList_resize((void**)&data, l + 1);
				data[l] = buf + j + 1;
			}
			j++;
		}
		buf[j] = '\0';

		int l = dynList_size(data);
		dynList_resize((void**)&data, l + 1);
		data[l] = 0;

		if (chdir(compileStatus.workingDir))
		{
			perror("chdir");
			printf("command line: '%s'\n", cmd);
			printf("working dir: '%s'\n", compileStatus.workingDir);
			printf("bad working dir\n");
			exit(1);
		}

		execvp(data[0], data);
		perror("execlp");
		printf("command line: '%s'\n", cmd);
		printf("working dir: '%s'\n", compileStatus.workingDir);
		printf("bad command line\n");
		exit(1);
	}
	else
	{
		char buf[512];
		close(stdoutWrite);
		int len = read(stdoutRead, buf, 512);
		while (len > 0)
		{
			writeMessagen(buf, len);
			len = read(stdoutRead, buf, 512);
		}
		// Parent process
		int status = 0;
		waitpid(pid, &status, 0);
		close(stdoutRead);
		pid = 0;
		if (status && ignoreExitCode == 0)
			compileStatus.failed = 1;
	}
	return 0;
}

int exportMap();

void* compileThread(void* e)
{
	while (1)
	{
		char c;
		read(pipeRead, &c, 1);
		compileStatus.currentStep = 0;
		clearMessage();
		for (int i = 0; i < compileStatus.stepCount; i++)
		{
			CompileStep* step = &compileStatus.compileSteps[i];
			writeMessagef("running %s\n\n", step->name);
			if (i == 0)
			{
				if (exportMap())
					compileStatus.failed = 1;
			}
			else
			{
				if (runCmd((char*)step->cmd, step->ignoreExitCode))
					compileStatus.failed = 1;
			}
			if (compileStatus.failed || compileStatus.currentStep == -1)
				break;
			compileStatus.currentStep++;
		}
	}
	return 0;
}

void killCompileProcess()
{
	if (pid)
		kill(pid, 9);
}

void resumeCompileThread()
{
	char c = 1;
	write(pipeWrite, &c, 1);
}

void startCompileThread()
{
	compileStatus.failed = 1;
	loadTaskList();
	char* p2ce = strdup(compileStatus.p2ce);
	int j = 0;
	for (int k = 0; k < strlen(p2ce); k++)
	{
		if (p2ce[k] == '%')
			continue;
		p2ce[j++] = p2ce[k];
	}
	p2ce[j] = 0;

	compileStatus.compileActive = 1;

	getcwd(compileStatus.curPath, 512);
	struct stat s;
	if (stat(p2ce, &s))
		compileStatus.compileActive = 0;

	int i = 0;
	j = 0;
	for (int i = 0; i < strlen(compileStatus.curPath); i++)
	{
		char c = compileStatus.curPath[i];
		if (c == ' ')
			compileStatus.curPathProc[j++] = '%';
		compileStatus.curPathProc[j++] = c;
	}
	compileStatus.curPathProc[j] = 0;

	free(p2ce);
	pipe(pipefd);
	pthread_create(&thread, 0, compileThread, 0);
}

#endif
