/*
Copyright (C) 2025-2026 NZ:P Team

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  

See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/
#include "../nzportable_def.h"
#include "menu_defs.h"
extern cvar_t coop;
extern int net_hostport;

//=============================================================================
/* PAUSE MENU */

// Waypoint saving in pause screen
extern cvar_t 	waypoint_mode;
int 			menu_paus_submenu;

void Menu_Resume(void)
{ 
	Music_Resume();

	key_dest = key_game; 
	m_state = m_none; 
	m_previous_state = m_state; 
}
void Menu_Configuration(void) { Menu_Configuration_Set(); key_dest = key_menu_pause; };
void Menu_Pause_EnterSubMenu(void)
{
	menu_paus_submenu = current_menu.cursor;
	Menu_ResetMenuButtons();
    Menu_SetSound(MENU_SND_ENTER);
}

void Menu_Pause_Yes(void)
{
    if (menu_paus_submenu == 1 && sv.active) {
		// User is restarting the map
		menu_paus_submenu = 0;
		key_dest = key_game;
		m_state = m_none;
		m_previous_state = m_state;

		if (music_paused) {
			Music_Resume();
		}

		SV_RestartServer ();
	} else if (menu_paus_submenu == 3 ||
               (menu_paus_submenu == 2 && !sv.active && coop.value)) {
		// User is returning to Main Menu
		menu_paus_submenu = 0;
		// Exit the map
		Menu_ExitMap();
	}

    Menu_Pause_EnterSubMenu();
}

void Menu_Pause_No (void)
{
    Menu_Pause_Set();
}

/*
===============
Menu_Pause_Set
===============
*/
void Menu_Pause_Set (void)
{
	Menu_ResetMenuButtons();
	S_StopAllSounds(true);
	Music_Pause();
	Menu_SetSound(MENU_SND_ENTER);

	menu_paus_submenu = 0;
	loadingScreen = 0;
	loadscreeninit = false;
	key_dest = key_menu_pause;
	m_state = m_pause;
	m_previous_state = m_state;
}

/*
===============
Menu_Pause_Draw
===============
*/
void Menu_Pause_Draw (void)
{
    // Background
	Menu_DrawCustomBackground (true);

	// Header
	Menu_DrawTitle ("PAUSED", MENU_COLOR_WHITE);
    if (coop.value && cls.state == ca_connected) {
        char entry[100];
        UI_SetAlignment(UI_ANCHOR_LEFT,UI_ANCHOR_TOP);
        if (sv.active) {
            snprintf(entry,sizeof(entry),"LAN HOST  %s:%d",Menu_LAN_Address(),net_hostport);
            Menu_DrawString(175,44,entry,255,255,150,255,vid.scale,0);
            int shown=0;
            for(int i=0;i<svs.maxclients&&shown<6;i++) {
                if(!svs.clients[i].active)continue;
                snprintf(entry,sizeof(entry),"PLAYER %d: %.24s",shown+1,svs.clients[i].name);
                Menu_DrawString(175,62+shown*13,entry,255,255,255,255,vid.scale,0);
                shown++;
            }
            int total=0;
            for(int i=0;i<svs.maxclients;i++) if(svs.clients[i].active) total++;
            snprintf(entry,sizeof(entry),"%d/%d CONNECTED",total,svs.maxclients);
            Menu_DrawString(175,62+shown*13+8,entry,255,255,150,255,vid.scale,0);
        }else {
            Menu_DrawString(175,44,"LAN CLIENT - CONNECTED",255,255,150,255,vid.scale,0);
        }
    }

	if (menu_paus_submenu == 0) {
		// Resume
		Menu_DrawButton (1, 0, "RESUME CARNAGE", "Return to Game.", Menu_Resume);
		// Restart
		if(!sv.active && coop.value)
            Menu_DrawButton(2,1,"OPTIONS","Tweak game options.",Menu_Configuration);
        else
            Menu_DrawButton (2, 1, "RESTART LEVEL", "Tough luck? Give things another go.", Menu_Pause_EnterSubMenu);
		// Options
		if(!sv.active && coop.value)
            Menu_DrawButton(3,2,"LEAVE LAN GAME","Disconnect from server.",Menu_Pause_EnterSubMenu);
        else
            Menu_DrawButton (3, 2, "OPTIONS", "Tweak Game related Options.", Menu_Configuration);
		// End game
		if(sv.active || !coop.value)
            Menu_DrawButton (4, 3, "END GAME", "Return to Main Menu.", Menu_Pause_EnterSubMenu);
	} else {
		Menu_DrawGreyButton (1,"RESUME CARNAGE");
		Menu_DrawGreyButton (2, !sv.active && coop.value ? "OPTIONS" : "RESTART LEVEL");
		Menu_DrawGreyButton (3, !sv.active && coop.value ? "LEAVE LAN GAME" : "OPTIONS");
		if(sv.active || !coop.value)Menu_DrawGreyButton (4, "END GAME");

		// Draw Sub Menu
		if (menu_paus_submenu == 1 && sv.active) {
			Menu_DrawSubMenu("Are you sure you want to restart?", "You will lose any progress that you have made.");
		} else if (menu_paus_submenu == 3 ||
                   (menu_paus_submenu == 2 && !sv.active && coop.value)) {
			Menu_DrawSubMenu("Are you sure you want to quit?", "You will lose any progress that you have made.");
		}
    
		Menu_DrawButton (7, 0, "GET ME OUTTA HERE!", "", Menu_Pause_Yes);
		Menu_DrawButton (8, 1, "I WILL PERSEVERE", "", Menu_Pause_No);
	}
	
}

