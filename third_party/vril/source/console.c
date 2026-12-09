/*
Copyright (C) 1996-1997 Id Software, Inc.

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
// console.c

#ifdef NeXT
#include <libc.h>
#endif
#ifndef _MSC_VER
#include <unistd.h>
#endif
#include <errno.h>
#include <fcntl.h>

#include "nzportable_def.h"
#ifdef PLATFORM_ANDROID
#include <SDL.h>
#endif

int 		con_linewidth;

float		con_cursorspeed = 4;

#define		CON_TEXTSIZE	16384

qboolean 	con_forcedup;		// because no entities to refresh

int			con_totallines;		// total lines in console scrollback
int			con_backscroll;		// lines up from bottom to display
int			con_current;		// where next message will be printed
int			con_x;				// offset in current line for next print
char		*con_text=0;

cvar_t		con_notifytime = {"con_notifytime","3"};		//seconds
cvar_t		con_textscale = {"con_textscale","1",true};	// console text size relative to the UI scale

// UI scale used by the console: lets the player trade readability for more lines/columns.
static float Con_Scale (float base)
{
	float f = con_textscale.value;
	if (f < 0.5f) f = 0.5f;
	if (f > 2.5f) f = 2.5f;
	return base * f;
}

#define	NUM_CON_TIMES 4
float		con_times[NUM_CON_TIMES];	// realtime time the line was generated
								// for transparent notify lines

int			con_vislines;

qboolean	con_debuglog;

#define		MAXCMDLINE	256
extern	char	key_lines[32][MAXCMDLINE];
extern	int		edit_line;
extern	int		key_linepos;
		

qboolean	con_initialized;

int			con_notifylines;		// scan lines to clear for notify lines

extern void M_Menu_Main_f (void);

#define MAXGAMEDIRLEN	1000
char debuglogfile[MAXGAMEDIRLEN + 1];


#ifdef PLATFORM_KEYBOARD_OSK
qboolean scr_osk_active = false;

void Con_SetOSKActive(qboolean active) 
{
	scr_osk_active = active;	
}

qboolean Con_isSetOSKActive(void) 
{
	return scr_osk_active;
}

void Con_DrawOSK(void) {
	if (scr_osk_active) {
		Menu_OSK_Draw();
	}
}
#endif // PLATFORM_KEYBOARD_OSK

qboolean console_enabled;
static keydest_t console_previous_key_dest;
static qboolean console_has_previous_key_dest;
/*
================
Con_ToggleConsole_f
================
*/
void Con_ToggleConsole_f (void)
{
	if (key_dest == key_console)
	{
		console_enabled = false;
#ifdef PLATFORM_KEYBOARD_OSK
		scr_osk_active = false;
#endif
		key_lines[edit_line][1] = 0;	// clear any typing
		key_linepos = 1;
		if (console_has_previous_key_dest)
			key_dest = console_previous_key_dest;
		else
		{
			key_dest = key_menu;
			Menu_Main_Set ();
		}
		console_has_previous_key_dest = false;
#ifdef PLATFORM_ANDROID
		SDL_StopTextInput ();
#endif
	} else {
		console_previous_key_dest = key_dest;
		console_has_previous_key_dest = true;
		console_enabled = true;
		key_dest = key_console;
#ifdef PLATFORM_ANDROID
		SDL_StartTextInput ();	// soft keyboard up as soon as the console opens
#endif
	}
		
	SCR_EndLoadingPlaque ();
	memset (con_times, 0, sizeof(con_times));
}

/*
================
Con_Clear_f
================
*/
void Con_Clear_f (void)
{
	if (con_text)
		Q_memset (con_text, ' ', CON_TEXTSIZE);
}

						
/*
================
Con_ClearNotify
================
*/
void Con_ClearNotify (void)
{
	int		i;
	
	for (i=0 ; i<NUM_CON_TIMES ; i++)
		con_times[i] = 0;
}

						
/*
================
Con_MessageMode_f
================
*/
extern qboolean team_message;

void Con_MessageMode_f (void)
{
	key_dest = key_message;
	team_message = false;
}

						
/*
================
Con_MessageMode2_f
================
*/
void Con_MessageMode2_f (void)
{
	key_dest = key_message;
	team_message = true;
}

						
/*
================
Con_CheckResize

If the line width has changed, reformat the buffer.
================
*/
void Con_CheckResize (void)
{
	int		i, j, width, oldwidth, oldtotallines, numlines, numchars;
	char	tbuf[CON_TEXTSIZE];

	width = (int)(vid.width / (8 * Con_Scale(vid.scale > 0 ? vid.scale : 1))) - 2;

	if (width == con_linewidth)
		return;

	if (width < 1)			// video hasn't been initialized yet
	{
		width = 38;
		con_linewidth = width;
		con_totallines = CON_TEXTSIZE / con_linewidth;
		Q_memset (con_text, ' ', CON_TEXTSIZE);
	}
	else
	{
		oldwidth = con_linewidth;
		con_linewidth = width;
		oldtotallines = con_totallines;
		con_totallines = CON_TEXTSIZE / con_linewidth;
		numlines = oldtotallines;

		if (con_totallines < numlines)
			numlines = con_totallines;

		numchars = oldwidth;
	
		if (con_linewidth < numchars)
			numchars = con_linewidth;

		Q_memcpy (tbuf, con_text, CON_TEXTSIZE);
		Q_memset (con_text, ' ', CON_TEXTSIZE);

		for (i=0 ; i<numlines ; i++)
		{
			for (j=0 ; j<numchars ; j++)
			{
				con_text[(con_totallines - 1 - i) * con_linewidth + j] =
						tbuf[((con_current - i + oldtotallines) %
							  oldtotallines) * oldwidth + j];
			}
		}

		Con_ClearNotify ();
	}

	con_backscroll = 0;
	con_current = con_totallines - 1;
}

/*
================
Con_Init
================
*/
void Con_Init (void)
{
	char 	*t2 = "/" FILE_SPECIAL_PREFIX "condebug.log" FILE_SPECIAL_SUFFIX;

	con_debuglog = COM_CheckParm("-condebug");

	if (con_debuglog)
	{
		if (strlen (com_gamedir) < (MAXGAMEDIRLEN - strlen (t2)))
		{
			sprintf (debuglogfile, "%s%s", com_gamedir, t2);
			unlink (debuglogfile);
		}
	}

	con_text = Hunk_AllocName (CON_TEXTSIZE, "context");
	Q_memset (con_text, ' ', CON_TEXTSIZE);
	con_linewidth = -1;
	Con_CheckResize ();
	
	Con_Printf ("Console initialized.\n");

//
// register our commands
//
	Cvar_RegisterVariable (&con_notifytime);
	Cvar_RegisterVariable (&con_textscale);

	Cmd_AddCommand ("toggleconsole", Con_ToggleConsole_f);
	Cmd_AddCommand ("messagemode", Con_MessageMode_f);
	Cmd_AddCommand ("messagemode2", Con_MessageMode2_f);
	Cmd_AddCommand ("clear", Con_Clear_f);
	con_initialized = true;
}


/*
===============
Con_Linefeed
===============
*/
void Con_Linefeed (void)
{
	con_x = 0;
	con_current++;
	Q_memset (&con_text[(con_current%con_totallines)*con_linewidth]
	, ' ', con_linewidth);
}

/*
================
Con_Print

Handles cursor positioning, line wrapping, etc
All console printing must go through this in order to be logged to disk
If no console is visible, the notify window will pop up.
================
*/
static void Con_PrintInternal (char *txt, qboolean notify)
{
	int		y;
	int		c, l;
	static int	cr;
	int		mask;
	
	con_backscroll = 0;

	if (txt[0] == 1)
	{
		mask = 128;		// go to colored text
		S_LocalSound ("misc/talk.wav");
	// play talk wav
		txt++;
	}
	else if (txt[0] == 2)
	{
		mask = 128;		// go to colored text
		txt++;
	}
	else
		mask = 0;


	while ( (c = *txt) )
	{
	// count word length
		for (l=0 ; l< con_linewidth ; l++)
			if ( txt[l] <= ' ')
				break;

	// word wrap
		if (l != con_linewidth && (con_x + l > con_linewidth) )
			con_x = 0;

		txt++;

		if (cr)
		{
			con_current--;
			cr = false;
		}

		
		if (!con_x)
		{
			Con_Linefeed ();
		// mark time for transparent overlay
			if (con_current >= 0)
				con_times[con_current % NUM_CON_TIMES] = notify ? realtime : 0;
		}

		switch (c)
		{
		case '\n':
			con_x = 0;
			break;

		case '\r':
			con_x = 0;
			cr = 1;
			break;

		default:	// display character and advance
			y = con_current % con_totallines;
			con_text[y*con_linewidth+con_x] = c | mask;
			con_x++;
			if (con_x >= con_linewidth)
				con_x = 0;
			break;
		}
		
	}
}

void Con_Print (char *txt)
{
	Con_PrintInternal (txt, true);
}


/*
================
Con_DebugLog
================
*/
void Con_DebugLog(char *file, char *fmt, ...)
{
    va_list argptr; 
    static char data[1024];
    int fd;
    size_t length;
    size_t written = 0;
    
    va_start(argptr, fmt);
    vsnprintf(data, sizeof(data), fmt, argptr);
    va_end(argptr);
    fd = open(file, O_WRONLY | O_CREAT | O_APPEND, 0666);
    if (fd < 0)
        return;

    length = strlen(data);
    while (written < length) {
        ssize_t result = write(fd, data + written, length - written);
        if (result > 0) {
            written += (size_t)result;
        } else if (result < 0 && errno == EINTR) {
            continue;
        } else {
            break;
        }
    }
    close(fd);
}


/*
================
Con_Printf

Handles cursor positioning, line wrapping, etc
================
*/
#define	MAXPRINTMSG	4096
static void Con_VPrintf (qboolean notify, char *fmt, va_list argptr)
{
	char		msg[MAXPRINTMSG];
	static qboolean	inupdate;
	
	vsnprintf (msg, sizeof(msg), fmt, argptr);

    // Fatal QCVM diagnostics must survive switching away from the game screen.
    // Avoid rendering or playing sounds while unwinding a broken VM.
    if (Sys_CaptureErrorOutput(msg))
    {
        Sys_Printf("%s", msg);
        if (con_debuglog)
            Con_DebugLog(debuglogfile, "%s", msg);
        return;
    }
	
// also echo to debugging console
	Sys_Printf ("%s", msg);	// also echo to debugging console

// log all messages to file
	if (con_debuglog)
		Con_DebugLog(debuglogfile, "%s", msg);

	if (!con_initialized)
		return;
		
	if (cls.state == ca_dedicated)
		return;		// no graphics mode

// write it to the scrollable buffer
	// Keep silent text off an existing line that may already be notifying.
	if (!notify && con_x)
		Con_PrintInternal ("\n", true);
	Con_PrintInternal (msg, notify);
	
// update the screen if the console is displayed
	if (cls.signon != SIGNONS && !scr_disabled_for_loading )
	{
	// protect against infinite loop if something in SCR_UpdateScreen calls
	// Con_Printd
		if (!inupdate)
		{
			inupdate = true;
			SCR_UpdateScreen ();
			inupdate = false;
		}
	}
}

void Con_Printf (char *fmt, ...)
{
	va_list argptr;
	va_start (argptr, fmt);
	Con_VPrintf (true, fmt, argptr);
	va_end (argptr);
}

// Write to console history and logs without displaying a notify overlay.
void Con_SilentPrintf (char *fmt, ...)
{
	va_list argptr;
	va_start (argptr, fmt);
	Con_VPrintf (false, fmt, argptr);
	va_end (argptr);
}

/*
================
Con_DPrintf

A Con_Printf that only shows up if the "developer" cvar is set
================
*/
void Con_DPrintf (char *fmt, ...)
{
	va_list		argptr;
	char		msg[MAXPRINTMSG];
		
	if (!developer.value)
		return;			// don't confuse non-developers with techie stuff...

	va_start (argptr,fmt);
	vsprintf (msg,fmt,argptr);
	va_end (argptr);
	
	Con_Printf ("%s", msg);
}


/*
==================
Con_SafePrintf

Okay to call even when the screen can't be updated
==================
*/
void Con_SafePrintf (char *fmt, ...)
{
	va_list		argptr;
	char		msg[1024];
	int			temp;
		
	va_start (argptr,fmt);
	vsprintf (msg,fmt,argptr);
	va_end (argptr);

	temp = scr_disabled_for_loading;
	scr_disabled_for_loading = true;
	Con_Printf ("%s", msg);
	scr_disabled_for_loading = temp;
}


/*
==============================================================================

DRAWING

==============================================================================
*/


/*
================
Con_DrawInput

The input line scrolls horizontally if typing goes beyond the right edge
================
*/
void Con_DrawInput (float scale)
{
	int		i;
	char	*text;

	if (key_dest != key_console && !con_forcedup)
		return;		// don't draw anything

	text = key_lines[edit_line];
	
// add the cursor frame
	text[key_linepos] = 10+((int)((float)realtime*con_cursorspeed)&1);
	
// fill out remainder with spaces
	for (i=key_linepos+1 ; i< con_linewidth ; i++)
		text[i] = ' ';
		
//	prestep if horizontally scrolling
	if (key_linepos >= con_linewidth)
		text += 1 + key_linepos - con_linewidth;
		
	// draw it
	for (i=0 ; i<con_linewidth ; i++)
		Draw_CharacterRGBA (((i+1)<<3)*scale, (con_vislines - 16)*scale,
			text[i], 255, 255, 255, 255, scale);

// remove cursor
	key_lines[edit_line][key_linepos] = 0;
}


/*
================
Con_DrawNotify

Draws the last few lines of output transparently over the game top
================
*/
void Con_DrawNotify (void)
{
	int		x, v;
	char	*text;
	int		i;
	float	time;
	extern char chat_buffer[];

	v = 0;

	if (sys_testmode.value <= 0)
	{
		for (i= con_current-NUM_CON_TIMES+1 ; i<=con_current ; i++)
		{
			if (i < 0)
				continue;
			time = con_times[i % NUM_CON_TIMES];
			if (time == 0)
				continue;
			time = (float)realtime - time;
			if (time > con_notifytime.value)
				continue;
			text = con_text + (i % con_totallines)*con_linewidth;

			clearnotify = 0;
			scr_copytop = 1;

			for (x = 0 ; x < con_linewidth ; x++)
				Draw_CharacterRGBA(((x + 1) << 3) * vid.scale, v * vid.scale,
				  text[x], 255, 255, 255, 255, vid.scale);

			v += 8;
		}
	}


	if (key_dest == key_message)
	{
		clearnotify = 0;
		scr_copytop = 1;
	
		x = 0;
		
		Draw_ColoredString(8 * vid.scale, v * vid.scale, "say:", 255, 255, 255, 255, vid.scale);
		while(chat_buffer[x])
		{
			Draw_CharacterRGBA(((x + 5) << 3) * vid.scale, v * vid.scale, chat_buffer[x], 255, 255, 255, 255, vid.scale);
			x++;
		}
		Draw_CharacterRGBA(((x + 5) << 3) * vid.scale, v * vid.scale, 10 + ((int)((float)realtime * con_cursorspeed) & 1), 255, 255, 255, 255, vid.scale);
		v += 8;
	}
	
	if (v > con_notifylines)
		con_notifylines = v;
}


/*
==============================================================================

TAB COMPLETION

==============================================================================
*/
#define CON_MAXMATCH 64
static char *con_matches[CON_MAXMATCH];
static int con_nmatches, con_ntotal;

static void Con_CollectMatch (char *name, void *ctx)
{
	int i;
	(void)ctx;
	for (i = 0; i < con_nmatches; i++)
		if (!strcmp (con_matches[i], name))
			return;
	con_ntotal++;
	if (con_nmatches < CON_MAXMATCH)
		con_matches[con_nmatches++] = name;
}

/*
================
Con_TabComplete

One match: complete it. Several: extend to the longest common prefix and list them.
================
*/
void Con_TabComplete (void)
{
	char	*line = key_lines[edit_line] + 1;
	int		len = Q_strlen (line), i, j, common;
	char	row[160];

	if (len == 0 || strchr (line, ' '))
		return;

	con_nmatches = con_ntotal = 0;
	Cmd_CompleteIterate (line, Con_CollectMatch, NULL);
	Cvar_CompleteIterate (line, Con_CollectMatch, NULL);
	if (!con_nmatches)
		return;

	common = Q_strlen (con_matches[0]);
	for (i = 1; i < con_nmatches; i++)
	{
		for (j = 0; j < common && con_matches[i][j] == con_matches[0][j]; j++)
			;
		common = j;
	}
	if (common > MAXCMDLINE - 3)
		common = MAXCMDLINE - 3;

	if (con_nmatches == 1)
	{
		Q_strncpyz (line, con_matches[0], MAXCMDLINE - 3);
		key_linepos = 1 + Q_strlen (line);
		key_lines[edit_line][key_linepos++] = ' ';
		key_lines[edit_line][key_linepos] = 0;
		return;
	}

	if (common > len)
	{
		memcpy (line, con_matches[0], common);
		line[common] = 0;
		key_linepos = 1 + common;
	}

	Con_Printf ("%i matches:\n", con_ntotal);
	row[0] = 0;
	for (i = 0; i < con_nmatches; i++)
	{
		if ((int)strlen (row) + (int)strlen (con_matches[i]) + 2 >= con_linewidth || (int)strlen (row) + (int)strlen (con_matches[i]) + 2 >= (int)sizeof(row))
		{
			Con_Printf ("%s\n", row);
			row[0] = 0;
		}
		strcat (row, con_matches[i]);
		strcat (row, "  ");
	}
	if (row[0])
		Con_Printf ("%s\n", row);
	if (con_ntotal > con_nmatches)
		Con_Printf ("... and %i more\n", con_ntotal - con_nmatches);
}

/*
================
Con_MaxBackscroll

How far the scrollback can be pulled up for the current window.
================
*/
int Con_MaxBackscroll (void)
{
	int rows = (con_vislines - 16) >> 3;
	int m = con_totallines - rows - 1;
	return m < 0 ? 0 : m;
}

#ifdef PLATFORM_ANDROID
/*
==============================================================================

TOUCH CONSOLE: button bar along the bottom, drag the text to scroll

==============================================================================
*/
typedef enum { CB_KEYBOARD, CB_TAB, CB_UP, CB_DOWN, CB_PASTE, CB_CLEAR, CB_PGUP, CB_PGDN, CB_SMALLER, CB_BIGGER, CB_CLOSE, CB_COUNT } con_button_t;
static const char *con_button_label[CB_COUNT] = { "KEYBOARD", "TAB", "UP", "DOWN", "PASTE", "CLEAR", "PGUP", "PGDN", "A-", "A+", "CLOSE" };

static int		con_tb_y, con_tb_h;			// bar position this frame (pixels); h == 0: not shown
static long long con_touch_id = -1;
static int		con_touch_origin = -1;		// button the finger went down on
static int		con_touch_pressed = -1;		// ... and still is over
static float	con_touch_y0;
static int		con_touch_scroll0, con_touch_dragging;

static int Con_ButtonAt (float x)
{
	int b = (int)(x / ((float)vid.width / CB_COUNT));
	return b < 0 ? 0 : b >= CB_COUNT ? CB_COUNT - 1 : b;
}

static void Con_DrawToolbar (int y, int h)
{
	int i, bw = (int)vid.width / CB_COUNT;

	con_tb_y = y;
	con_tb_h = h;
	Draw_FillByColor (0, y, (int)vid.width, h, 10, 10, 14, 245);
	for (i = 0; i < CB_COUNT; i++)
	{
		int		on = (con_touch_pressed == i);
		char	*label = (char *)con_button_label[i];
		int		tw = getTextWidth (label, vid.scale);

		Draw_FillByColor (i * bw + 2, y + 2, bw - 4, h - 4, on ? 110 : 45, on ? 110 : 45, on ? 150 : 62, 255);
		Draw_ColoredString (i * bw + (bw - tw) / 2, y + (h - (int)(8 * vid.scale)) / 2, label, 255, 255, 255, 255, vid.scale);
	}
}

static void Con_ToolbarAction (int b)
{
	switch (b)
	{
	case CB_KEYBOARD:
		if (SDL_IsTextInputActive ()) SDL_StopTextInput (); else SDL_StartTextInput ();
		break;
	case CB_TAB:	Con_TabComplete (); break;
	case CB_UP:		Key_Console (K_UPARROW); break;
	case CB_DOWN:	Key_Console (K_DOWNARROW); break;
	case CB_PASTE:
	{
		char *clip = SDL_GetClipboardText (), *p;
		if (clip)
		{
			for (p = clip; *p && *p != '\n' && *p != '\r'; p++)
				if (*p >= 32 && *p < 127)
					Key_Console (*p);
			SDL_free (clip);
		}
		break;
	}
	case CB_CLEAR:
		key_lines[edit_line][1] = 0;
		key_linepos = 1;
		break;
	case CB_PGUP:
		con_backscroll += ((con_vislines - 16) >> 3) - 2;
		if (con_backscroll > Con_MaxBackscroll ()) con_backscroll = Con_MaxBackscroll ();
		break;
	case CB_PGDN:
		con_backscroll -= ((con_vislines - 16) >> 3) - 2;
		if (con_backscroll < 0) con_backscroll = 0;
		break;
	case CB_SMALLER:	Cvar_SetValue ("con_textscale", con_textscale.value - 0.15f); break;
	case CB_BIGGER:		Cvar_SetValue ("con_textscale", con_textscale.value + 0.15f); break;
	case CB_CLOSE:		Con_ToggleConsole_f (); break;
	}
}

/*
================
Con_TouchEvent

phase 0 = finger down, 1 = move, 2 = up; x/y in screen pixels.
Returns true when the event belongs to the console (always, while it is open).
================
*/
qboolean Con_TouchEvent (int phase, long long id, float x, float y)
{
	if (key_dest != key_console)
		return false;

	if (phase == 0)
	{
		if (con_touch_id != -1)
			return true;			// one finger at a time
		con_touch_id = id;
		con_touch_y0 = y;
		con_touch_scroll0 = con_backscroll;
		con_touch_dragging = 0;
		con_touch_origin = (con_tb_h > 0 && y >= con_tb_y) ? Con_ButtonAt (x) : -1;
		con_touch_pressed = con_touch_origin;
		return true;
	}

	if (id != con_touch_id)
		return true;

	if (phase == 1)
	{
		if (con_touch_origin >= 0)
			con_touch_pressed = (y >= con_tb_y && Con_ButtonAt (x) == con_touch_origin) ? con_touch_origin : -1;
		else
		{
			float dy = y - con_touch_y0;
			if (!con_touch_dragging && (dy > 10 * vid.scale || dy < -10 * vid.scale))
				con_touch_dragging = 1;
			if (con_touch_dragging)
			{
				// dragging down pulls older text into view
				con_backscroll = con_touch_scroll0 + (int)(dy / (8 * Con_Scale (vid.scale)));
				if (con_backscroll > Con_MaxBackscroll ()) con_backscroll = Con_MaxBackscroll ();
				if (con_backscroll < 0) con_backscroll = 0;
			}
		}
		return true;
	}

	// finger up
	if (con_touch_pressed >= 0)
		Con_ToolbarAction (con_touch_pressed);
	else if (con_touch_origin < 0 && !con_touch_dragging)
		SDL_StartTextInput ();		// a tap on the text brings the keyboard back
	con_touch_id = -1;
	con_touch_origin = con_touch_pressed = -1;
	return true;
}
#endif /* PLATFORM_ANDROID */

/*
================
Con_DrawConsole

Draws the console with the solid background
The typing input line at the bottom should only be drawn if typing is allowed
================
*/
void Con_DrawConsole (int lines, qboolean drawinput, float scale)
{
	int				i, x, y;
	int				rows;
	char			*text;
	int				j;
	
	int				tb = 0, full = lines;

	if (lines <= 0)
		return;

	scale = Con_Scale (scale);
	Con_CheckResize ();		// text size (con_textscale) may have changed

// draw the background
	Draw_ConsoleBackground (lines);
	if (!console_enabled && !developer.value)
		return;

#ifdef PLATFORM_ANDROID
	con_tb_h = 0;
	if (drawinput)
		tb = (int)(24 * vid.scale);		// touch button bar sits under the prompt
#endif

// Console will look off without this
	lines = (int)((lines - tb)/scale);

// draw the text
	con_vislines = lines;

	rows = (lines-16)>>3;		// rows of text to draw
	y = lines - 16 - (rows<<3);	// may start slightly negative

	for (i= con_current - rows + 1 ; i<=con_current ; i++, y+=8 )
	{
		j = i - con_backscroll;
		if (j<0)
			j = 0;
		text = con_text + (j % con_totallines)*con_linewidth;

		for (x=0 ; x<con_linewidth ; x++)
		Draw_CharacterRGBA ( ((x+1)<<3)*scale, y*scale, text[x], 255, 255, 255, 255, scale);
	}

// draw the input prompt, user text, and cursor if desired
#ifndef __WII__
	if (drawinput)
		Con_DrawInput (scale);
#endif // __WII__

#ifdef PLATFORM_KEYBOARD_OSK
	Con_DrawOSK();	
#endif

#ifdef PLATFORM_ANDROID
	if (tb)
		Con_DrawToolbar (full - tb, tb);
#endif
}

/*
==================
Con_NotifyBox
==================
*/
void Con_NotifyBox (char *text)
{
	double		t1, t2;

// during startup for sound / cd warnings
	Con_Printf("\n\n\35\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\37\n");

	Con_Printf (text);

	Con_Printf ("Press a key.\n");
	Con_Printf("\35\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\36\37\n");

	key_count = -2;		// wait for a key down and up
	key_dest = key_console;

	do
	{
		t1 = Sys_FloatTime ();
		SCR_UpdateScreen ();
		Sys_SendKeyEvents ();
#ifdef __WII__
		IN_Commands ();
#endif
		t2 = Sys_FloatTime ();
		realtime += t2-t1;		// make the cursor blink
	} while (key_count < 0);

	Con_Printf ("\n");
	key_dest = key_game;
	realtime = 0;				// put the cursor back to invisible
}

