// SPDX-License-Identifier: GPL-2.0-or-later
/* Stand-in for the engine header so third_party/vril/source/i18n.c builds on the host. */
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char byte;
typedef struct { char *name, *string; unsigned flags; float value; } cvar_t;
#define MAX_OSPATH 256
extern int com_filesize;
extern char com_gamedir[MAX_OSPATH];
byte *COM_LoadTempFile(char *path);
void COM_WriteFile(char *filename, void *data, int len);
void Con_Printf(const char *fmt, ...);
void Cvar_RegisterVariable(cvar_t *variable);
void Cmd_AddCommand(char *name, void (*function)(void));
int Cmd_Argc(void);
char *Cmd_Argv(int arg);
