// SPDX-License-Identifier: GPL-2.0-or-later
/* Just enough of the engine for menu_touch_screens.c to compile and run on the host (tests/touch_screens_test.c). The runner copies
 * the real file with its two engine includes pointed here. */
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

typedef int qboolean;
#define true 1
#define false 0
typedef struct { const char *name; const char *string; qboolean archive; float value; } cvar_t;

enum { m_none, m_main, m_pause, m_configuration, m_bindings, m_stockmaps, m_custommaps, m_lobby, m_gamesettings, m_lan, m_lancreate,
       m_lanfind, m_lanhost, m_bios, m_credits };
#define MENU_SND_NAVIGATE 1
#define MENU_SND_ENTER 2
#define MENU_SND_BEEP 3
#define K_ESCAPE 27
#define MAP_CATEGORY_USER 0
#define MAP_CATEGORY_WAW 1
#define MAP_CATEGORY_NZP 2
#define MAP_CATEGORY_NZPBETA 3
#define MAP_CATEGORY_BLACKOPSDS 4
extern int m_state, MENU_KEY_BACK, menu_is_solo, num_user_maps, num_stock_maps, in_bind;
extern double realtime;
/* the lobby's state, declared exactly as in menu_defs.h (startround and hordesize are ARRAYS in the engine) */
extern char *gamemode, *difficulty, *magic, *headshotonly, *fastrounds;
extern char startround[8], hordesize[8];
extern float menu_lobby_countdown;
extern int support_gamesettings, menu_paus_submenu;
typedef struct { int width, height; } viddef_t;
extern viddef_t vid;
typedef struct { qboolean occupied; int map_allow_game_settings, map_use_thumbnail; char *map_name, *map_name_pretty, *map_desc[8], *map_author, *map_thumbnail_path; } usermap_t;
typedef struct { char *bsp_name; int category; } stockmap_t;
extern usermap_t custom_maps[];
extern stockmap_t stock_maps[];
extern int menu_usermap_image[];
extern char *current_selected_bsp;
#define NZP_MAX_LAN_PLAYERS 10   /* nzportable_def.h */
typedef struct { int active, spawned; char name[16]; } client_t;
typedef struct { int maxclients; client_t clients[NZP_MAX_LAN_PLAYERS]; } server_static_t;
typedef struct { int active; char name[64]; } server_t;
extern server_static_t svs;
extern server_t sv;

void Menu_SetSound(int type);
void Draw_FillByColor(int x, int y, int w, int h, int r, int g, int b, int a);
void Draw_ColoredString(int x, int y, char *s, float r, float g, float b, float a, float scale);
int getTextWidth(char *s, float scale);
void Draw_StretchPic(int x, int y, int texnum, int w, int h);
void Draw_StretchPicBand(int x, int y, int pic, int width, int height, int clip_y0, int clip_y1);
float Cvar_VariableValue(char *name);
void Cvar_SetValue(const char *name, float value);
void Menu_SetPreviousMenu(void);
void Menu_DrawCustomBackground(qboolean draw_images);
void Menu_DrawBuildDate(void);
int Menu_GetMapImage(char *bsp);
void Menu_Main_Set(void);
void Menu_StockMaps_Set(void);
void Menu_CustomMaps_Set(void);
void Menu_GameSettings_Set(void);
void Menu_Configuration_Set(void);
void Menu_Credits_Set(void);
void Menu_Bios_Set(void);
void Menu_LAN_Set(void);
void Menu_LANCreate_Set(void);
void Menu_LAN_HostStart(void);
void Menu_LAN_HostClose(void);
int Menu_LAN_Slots(void);
const char *Menu_LAN_Address(void);
void Menu_UnbindCommand(char *command);
/* the same prototypes as menu_defs.h */
const char *Menu_LAN_Status(void);
int Menu_LAN_HasNetwork(void);
int Menu_LAN_Searching(void);
void Menu_LAN_SetSlots(int slots);
int Menu_LAN_ListCount(void);
int Menu_LAN_ListEntry(int i, char *name, int name_size, char *map, int map_size, char *address, int address_size, int *users, int *maxusers);
void Menu_LAN_ConnectIndex(int index);
int Menu_LAN_PlayerInfo(int slot, char *name, int name_size, int *ready);
int Menu_LAN_AllReady(void);
const char *Menu_LAN_ServerName(void);
const char *Menu_LAN_PlayerName(void);
const char *Menu_LAN_MapName(void);
int Menu_Bios_Count(void);
const char *Menu_Bios_Name(int i);
const char *Menu_Bios_Map(int i);
int Menu_Bios_Locked(int i);
const char *Menu_Bios_Text(int i);
int Menu_Bios_DrawPortrait(int i, int x, int y, int height);
int Menu_Credits_Count(void);
const char *Menu_Credits_Header(int i);
const char *Menu_Credits_Names(int i);
void Menu_Bindings_Listen(char *command);
void Menu_Bindings_StopListening(void);
const char *Menu_Bindings_KeyName(char *command);
