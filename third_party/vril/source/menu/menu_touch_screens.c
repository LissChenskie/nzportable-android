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
*/
#include "../nzportable_def.h"
#include "menu_defs.h"

#ifdef PLATFORM_ANDROID
/* Touch versions of the main menu, the pause menu, map selection, the lobby and the game settings. The screen toolkit (hub of big
 * buttons, grid of cards, lists, dialogs, gestures) is android/native/touch_menu.c; this file says what each screen shows and what
 * each tap does. Every button calls the engine function the old mouse-style menu called, so the game flow is unchanged. */
#include "touch_menu.h"

extern cvar_t coop;
extern int net_hostport;
extern float VID_PixelsPerMM(void);
extern void Menu_Pause_Yes(void);
void Menu_SetPreviousMenu(void);
void Menu_Solo(void);
void Menu_Quit(void);
void Menu_Resume(void);
void Menu_Configuration(void);
void Menu_StockMaps_PickIndex(int index);
int Menu_CustomMaps_ListedCount(void);
int Menu_CustomMaps_ListedIndex(int i);
void Menu_CustomMaps_PickIndex(int map_index);
float Menu_Lobby_Tick(void);
int Menu_GetMapImage(char *bsp_name);
void Menu_StockMaps_SetRandomMap(void);
void Menu_StockMaps_SetMainMenu(void);
void Menu_Lobby_SetCountdown(void);
void Menu_Lobby_SetBack(void);
void Menu_LAN_Find_Set(void);
void Menu_LAN_RequestIp(void);
void Menu_LAN_RequestPlayerName(void);
void Menu_LAN_RequestName(void);
void Menu_LAN_MapSelect(void);
void Menu_Bindings_PrevMenu(void);

#define CARD_ID_STOCK 1000
#define CARD_ID_USER 2000

/* what a row is, per screen */
enum {
    S_NONE = 0,
    S_MAIN_SOLO, S_MAIN_COOP, S_MAIN_CONFIG, S_MAIN_BIOS, S_MAIN_CREDITS, S_MAIN_QUIT,
    S_PAUSE_RESUME, S_PAUSE_RESTART, S_PAUSE_OPTIONS, S_PAUSE_LEAVE, S_PAUSE_END,
    S_LOBBY_START, S_LOBBY_SETTINGS, S_LOBBY_BACK,
    S_GS_MODE, S_GS_DIFFICULTY, S_GS_ROUND, S_GS_MAGIC, S_GS_HEADSHOT, S_GS_FAST, S_GS_HORDE,
    S_LAN_CREATE, S_LAN_FIND, S_LAN_IP, S_LAN_NICK, S_LAN_BACK,
    S_LC_NAME, S_LC_NICK, S_LC_SLOTS, S_LC_DIFF, S_LC_ROUND, S_LC_MAP,
    S_LF_REFRESH, S_LH_START, S_LH_CLOSE, S_BIO_BACK
};
#define LF_ID 3000      /* rows of the server list */
#define BIO_ID 4000     /* rows of the character list */
#define BIND_ID 5000    /* rows of the key bindings */

typedef struct {
    int state;
    void (*build)(void);                       /* sets the layout and the rows for this frame */
    void (*event)(const tm_event *ev, int id); /* a tap on the row with this id (or a rail / dialog event) */
    void (*back)(void);                        /* Back; NULL: the menu system's default */
    int background;                            /* draw the engine's art first (it shows where the screen is transparent) */
} screen_def;

static tm_state scr;
static int scr_ready, scr_state = -1;
static void (*dialog_confirm)(void);
static void (*dialog_cancel)(void);      /* runs when a dialog is cancelled by its button or a tap outside */

static void backend_fill(void *user, int x, int y, int w, int h, int r, int g, int b, int a) { (void)user; Draw_FillByColor(x, y, w, h, r, g, b, a); }
static void backend_text(void *user, int x, int y, const char *s, int scale, int r, int g, int b, int a) { (void)user; Draw_ColoredString(x, y, (char *)s, r, g, b, a, (float)scale); }
static int backend_width(void *user, const char *s, int scale) { (void)user; return getTextWidth((char *)s, (float)scale); }
static void backend_pic(void *user, int image, int x, int y, int w, int h) { (void)user; if (image >= 0) Draw_StretchPic(x, y, image, w, h); }
static void backend_pic_clipped(void *user, int image, int x, int y, int w, int h, int clip_y0, int clip_y1) { (void)user; Draw_StretchPicBand(x, y, image, w, h, clip_y0, clip_y1); }
static const tm_backend backend = {NULL, backend_fill, backend_text, backend_width, backend_pic, backend_pic_clipped};

/* ---------- helpers used by the screens ---------- */

static tm_item *add_button(int id, const char *label, int style, int enabled) {
    tm_item *it = tm_add_item(&scr, TM_BUTTON, id, label, "");
    if (it) { it->style = style; it->enabled = enabled; }
    return it;
}
static void upper(char *dst, int size, const char *src) {
    int i = 0;
    for (; src && src[i] && i < size - 1; i++) dst[i] = (char)((src[i] >= 'a' && src[i] <= 'z') ? src[i] - 32 : src[i]);
    dst[i] = 0;
}
static void ask(const char *title, const char *message, const char *ok, const char *cancel, void (*confirm)(void)) {
    dialog_confirm = confirm;
    dialog_cancel = NULL;
    tm_dialog_open(&scr, title, message, ok, cancel, 1);
    Menu_SetSound(MENU_SND_ENTER);
}
static void ptext(const tm_backend *b, int x, int y, const char *s, int scale, int r, int g, int bl) { b->text(b->user, x, y, s, scale, r, g, bl, 255); }

/* the record of a map (stock maps are in the same list) */
static int find_map(const char *bsp) {
    if (!bsp) return -1;
    for (int i = 0; i < num_user_maps; i++)
        if (custom_maps[i].map_name && !strcmp(custom_maps[i].map_name, bsp)) return i;
    return -1;
}
static const char *category_badge(int category) {
    switch (category) {
        case MAP_CATEGORY_NZPBETA: return "NZ:P BETA";
        case MAP_CATEGORY_WAW: return "WORLD AT WAR";
        case MAP_CATEGORY_NZP: return "NZ:P ORIGINAL";
        case MAP_CATEGORY_BLACKOPSDS: return "BLACK OPS DS";
        default: return "USERMAP";
    }
}

/* ================= MAIN MENU ================= */

static void quit_game(void) { Menu_Quit(); }
static void panel_main(void *user, const tm_backend *b, int x, int y, int w, int h) { (void)user; (void)b; (void)x; (void)y; (void)w; (void)h; Menu_DrawBuildDate(); }
static void build_main(void) {
    tm_set_layout(&scr, TM_LAYOUT_HUB, 1, "MAIN MENU");
    tm_set_panel(&scr, panel_main, NULL);
    tm_set_categories(&scr, NULL, 0, 0);
    tm_begin_items(&scr);
    add_button(S_MAIN_SOLO, "SOLO", TM_STYLE_PRIMARY, 1);
    add_button(S_MAIN_COOP, "COOPERATIVE", TM_STYLE_NORMAL, 1);
    add_button(S_MAIN_CONFIG, "CONFIGURATION", TM_STYLE_NORMAL, 1);
    add_button(S_MAIN_BIOS, "CHARACTER BIOS", TM_STYLE_NORMAL, 1);
    add_button(S_MAIN_CREDITS, "CREDITS", TM_STYLE_NORMAL, 1);
    add_button(S_MAIN_QUIT, "QUIT GAME", TM_STYLE_DANGER, 1);
    tm_end_items(&scr);
}
static void event_main(const tm_event *ev, int id) {
    (void)ev;
    switch (id) {
        case S_MAIN_SOLO: Menu_Solo(); break;
        case S_MAIN_COOP: Menu_LAN_Set(); break;
        case S_MAIN_CONFIG: Menu_Configuration_Set(); break;
        case S_MAIN_BIOS: Menu_Bios_Set(); break;
        case S_MAIN_CREDITS: Menu_Credits_Set(); break;
        case S_MAIN_QUIT: ask("QUIT GAME?", "Are you sure you want to quit? You will lose any progress that you have made.", "GET ME OUTTA HERE!", "I WILL PERSEVERE", quit_game); break;
        default: break;
    }
}

/* ================= PAUSE MENU ================= */

static int pause_client(void) { return !sv.active && coop.value; }
static void pause_restart(void) { menu_paus_submenu = 1; Menu_Pause_Yes(); }
static void pause_leave(void) { menu_paus_submenu = pause_client() ? 2 : 3; Menu_Pause_Yes(); }

static void panel_pause(void *user, const tm_backend *b, int x, int y, int w, int h) {
    (void)user; (void)w;
    /* a LAN game: who is hosting, who is connected (what the old pause menu showed) */
    if (!(coop.value && svs.maxclients > 1)) return;
    char line[96];
    const int pad = scr.pad * 2, line_h = 8 * scr.text_small + scr.pad;
    int ty = y + pad;
    if (sv.active) {
        snprintf(line, sizeof(line), "LAN HOST  %s:%d", Menu_LAN_Address(), net_hostport);
        ptext(b, x + pad, ty, line, scr.text_small, 255, 255, 0);
        ty += line_h;
        for (int i = 0; i < svs.maxclients; i++) {
            if (!svs.clients[i].active) continue;
            snprintf(line, sizeof(line), "%s", svs.clients[i].name);
            ptext(b, x + pad, ty, line, scr.text_small, 235, 235, 235);
            ty += line_h;
            if (ty > y + h - line_h) break;
        }
    } else {
        ptext(b, x + pad, ty, "CONNECTED TO A LAN HOST", scr.text_small, 255, 255, 0);
    }
}
static void build_pause(void) {
    tm_set_layout(&scr, TM_LAYOUT_HUB, 1, "PAUSED");
    tm_set_panel(&scr, panel_pause, NULL);
    tm_set_categories(&scr, NULL, 0, 0);
    tm_begin_items(&scr);
    add_button(S_PAUSE_RESUME, "RESUME CARNAGE", TM_STYLE_PRIMARY, 1);
    if (!pause_client()) add_button(S_PAUSE_RESTART, "RESTART LEVEL", TM_STYLE_NORMAL, sv.active);
    add_button(S_PAUSE_OPTIONS, "OPTIONS", TM_STYLE_NORMAL, 1);
    if (pause_client()) add_button(S_PAUSE_LEAVE, "LEAVE LAN GAME", TM_STYLE_DANGER, 1);
    else add_button(S_PAUSE_END, "END GAME", TM_STYLE_DANGER, 1);
    tm_end_items(&scr);
}
static void event_pause(const tm_event *ev, int id) {
    (void)ev;
    switch (id) {
        case S_PAUSE_RESUME: Menu_Resume(); break;
        case S_PAUSE_OPTIONS: Menu_Configuration(); break;
        case S_PAUSE_RESTART: ask("RESTART LEVEL?", "Are you sure you want to restart? You will lose any progress that you have made.", "RESTART", "CANCEL", pause_restart); break;
        case S_PAUSE_END: ask("END GAME?", "Are you sure you want to end the game and return to the main menu?", "END GAME", "CANCEL", pause_leave); break;
        case S_PAUSE_LEAVE: ask("LEAVE LAN GAME?", "Are you sure you want to leave the game and return to the main menu?", "LEAVE", "STAY", pause_leave); break;
        default: break;
    }
}
static void back_pause(void) { Menu_Resume(); }

/* ================= MAP SELECTION (stock maps and user maps) ================= */

static void build_maps(void) {
    static const char *cats[3] = {"STOCK MAPS", "USER MAPS", "RANDOM"};
    const int stock = m_state == m_stockmaps;
    tm_set_layout(&scr, TM_LAYOUT_RAIL, 0, "");
    tm_set_categories(&scr, cats, 3, stock ? 0 : 1);
    tm_set_rail_action(&scr, 2, 1);                     /* RANDOM picks a map, it is not a list */
    tm_set_grid(&scr, scr.list_w / scr.ppmm >= 95.f ? 3 : 2);
    tm_begin_items(&scr);
    tm_add_item(&scr, TM_HEADER, 0, menu_is_solo ? "SOLO: PICK A MAP" : "CO-OP: PICK A MAP", "");
    if (stock) {
        for (int i = 0; i < num_stock_maps; i++) {
            const int rec = find_map(stock_maps[i].bsp_name);
            char name[48];
            upper(name, sizeof(name), rec >= 0 && custom_maps[rec].map_name_pretty ? custom_maps[rec].map_name_pretty : stock_maps[i].bsp_name);
            tm_item *c = tm_add_item(&scr, TM_CARD, CARD_ID_STOCK + i, name, "");
            if (!c) break;
            c->image = Menu_GetMapImage(stock_maps[i].bsp_name);
            snprintf(c->badge, sizeof(c->badge), "%s", category_badge(stock_maps[i].category));
        }
    } else {
        const int n = Menu_CustomMaps_ListedCount();
        for (int i = 0; i < n; i++) {
            const int rec = Menu_CustomMaps_ListedIndex(i);
            char name[48];
            upper(name, sizeof(name), custom_maps[rec].map_name_pretty ? custom_maps[rec].map_name_pretty : custom_maps[rec].map_name);
            tm_item *c = tm_add_item(&scr, TM_CARD, CARD_ID_USER + i, name, "");
            if (!c) break;
            c->image = menu_usermap_image[rec];
            snprintf(c->badge, sizeof(c->badge), "%s", category_badge(MAP_CATEGORY_USER));
        }
        if (n == 0) tm_add_item(&scr, TM_TEXT, 0, "No user maps found. Copy a map into the user maps folder and open this screen again.", "");
    }
    tm_end_items(&scr);
}
static void event_maps(const tm_event *ev, int id) {
    if (ev->kind == TM_EV_CATEGORY) {
        if (ev->item == 0 && m_state != m_stockmaps) Menu_StockMaps_Set();
        else if (ev->item == 1 && m_state != m_custommaps) Menu_CustomMaps_Set();
    } else if (ev->kind == TM_EV_RAIL_ACTION) {
        Menu_StockMaps_SetRandomMap();
    } else if (ev->kind == TM_EV_CARD) {
        if (id >= CARD_ID_USER) Menu_CustomMaps_PickIndex(Menu_CustomMaps_ListedIndex(id - CARD_ID_USER));
        else Menu_StockMaps_PickIndex(id - CARD_ID_STOCK);
    }
}
static void back_maps(void) { Menu_StockMaps_SetMainMenu(); }

/* ================= LOBBY ================= */

static float lobby_delta;
static void panel_lobby(void *user, const tm_backend *b, int x, int y, int w, int h) {
    (void)user;
    const int rec = find_map(current_selected_bsp);
    const int pad = scr.pad * 2, small = scr.text_small, line_h = 8 * small + scr.pad;
    /* the map: picture, name, author, description */
    int iw = (int)(h * 0.38f * 16.f / 9.f);
    if (iw > w * 55 / 100) iw = w * 55 / 100;
    const int ih = iw * 9 / 16;
    const int ix = x + (w - iw) / 2, iy = y + pad;
    b->fill(b->user, ix - 2, iy - 2, iw + 4, ih + 4, 0, 0, 0, 200);
    if (rec >= 0 && menu_usermap_image[rec] >= 0 && b->pic) b->pic(b->user, menu_usermap_image[rec], ix, iy, iw, ih);
    int ty = iy + ih + pad;
    char name[64];
    upper(name, sizeof(name), rec >= 0 && custom_maps[rec].map_name_pretty ? custom_maps[rec].map_name_pretty : current_selected_bsp ? current_selected_bsp : "");
    b->text(b->user, x + (w - b->text_width(b->user, name, scr.text_main)) / 2, ty, name, scr.text_main, 255, 255, 0, 255);
    ty += 8 * scr.text_main + scr.pad;
    if (rec >= 0) {
        for (int i = 0; i < 8 && custom_maps[rec].map_desc[i] && ty < y + h - 6 * line_h; i++) {
            const char *d = custom_maps[rec].map_desc[i];
            ptext(b, x + (w - b->text_width(b->user, d, small)) / 2, ty, d, small, 205, 205, 212);
            ty += line_h - scr.pad / 2;
        }
    }
    /* the rules */
    const char *labels[7] = {"MODE", "DIFFICULTY", "START ROUND", "MAGIC", "HEADSHOTS ONLY", "FAST ROUNDS", "HORDE SIZE"};
    const char *values[7] = {gamemode, difficulty, startround, magic, headshotonly, fastrounds, hordesize};
    const int col_w = (w - 2 * pad) / 2;
    const int ry = y + h - 4 * line_h - pad - (lobby_delta > 0 ? 2 * line_h : 0);
    for (int i = 0; i < 7; i++) {
        const int cx = x + pad + (i / 4) * col_w, cy = ry + (i % 4) * line_h;
        const char *v = values[i] ? values[i] : "";
        int sc = small;                                 /* a label and its value share half the panel: smaller text until both fit */
        while (sc > 2 && b->text_width(b->user, labels[i], sc) + b->text_width(b->user, v, sc) + pad > col_w - pad) sc--;
        const int off = (8 * (small - sc)) / 2;
        ptext(b, cx, cy + off, labels[i], sc, 150, 150, 160);
        ptext(b, cx + col_w - pad - b->text_width(b->user, v, sc), cy + off, v, sc, 255, 255, 0);
    }
    /* the countdown */
    if (lobby_delta > 0) {
        char starting[48];
        snprintf(starting, sizeof(starting), "GAME STARTING IN..  %i", (int)lobby_delta);
        const int sy = y + h - 2 * line_h;
        b->text(b->user, x + (w - b->text_width(b->user, starting, small)) / 2, sy, starting, small, 255, 255, 255, 255);
        const int full = w - 2 * pad, bar = (int)(full * (lobby_delta / 6.f));
        b->fill(b->user, x + pad, sy + 8 * small + scr.pad / 2, full, scr.pad, 40, 40, 48, 255);
        b->fill(b->user, x + pad, sy + 8 * small + scr.pad / 2, bar > full ? full : bar, scr.pad, 214, 48, 48, 255);
    }
}
static void build_lobby(void) {
    lobby_delta = Menu_Lobby_Tick();                   /* beeps, and starts the match when the countdown ends */
    tm_set_layout(&scr, TM_LAYOUT_HUB, 1, menu_is_solo ? "PRE-GAME" : "CREATE LAN GAME");
    tm_set_panel(&scr, panel_lobby, NULL);
    tm_set_categories(&scr, NULL, 0, 0);
    tm_begin_items(&scr);
    if (menu_lobby_countdown == 0) add_button(S_LOBBY_START, menu_is_solo ? "START GAME" : "OPEN LAN LOBBY", TM_STYLE_PRIMARY, 1);
    else add_button(S_LOBBY_START, "CANCEL", TM_STYLE_DANGER, 1);
    add_button(S_LOBBY_SETTINGS, support_gamesettings ? "GAME SETTINGS" : "NOT SUPPORTED", TM_STYLE_NORMAL, support_gamesettings);
    add_button(S_LOBBY_BACK, "BACK", TM_STYLE_NORMAL, 1);
    tm_end_items(&scr);
}
static void event_lobby(const tm_event *ev, int id) {
    (void)ev;
    switch (id) {
        case S_LOBBY_START: Menu_Lobby_SetCountdown(); break;      /* starts the countdown, or cancels it */
        case S_LOBBY_SETTINGS: Menu_GameSettings_Set(); break;
        case S_LOBBY_BACK: Menu_Lobby_SetBack(); break;
        default: break;
    }
}
static void back_lobby(void) { Menu_Lobby_SetBack(); }

/* ================= GAME SETTINGS ================= */

static float cv(const char *name) { return Cvar_VariableValue((char *)name); }
static const float game_mode_values[6] = {0, 2, 3, 4, 5, 6};   /* the old menu skips 1 (Grief) too */
static void fill_game_settings(tm_item *it) {
    switch (it->id) {
        case S_GS_MODE: {
            static const char *labels[6] = {"CLASSIC", "GUN GAME", "HARDCORE", "WILD WEST", "STICKS & STONES", "FEVER"};
            it->choice_count = 6;
            for (int i = 0; i < 6; i++) {
                snprintf(it->choice_label[i], sizeof(it->choice_label[i]), "%s", labels[i]);
                it->choice_enabled[i] = 1;
                if (game_mode_values[i] == cv("sv_gamemode")) it->choice_current = i;
            }
            if (it->choice_current >= 0) snprintf(it->value_text, sizeof(it->value_text), "%s", labels[it->choice_current]);
            break;
        }
        case S_GS_DIFFICULTY: {
            static const char *labels[4] = {"NORMAL", "EASY", "HARD", "NIGHTMARE"};
            it->choice_count = 4;
            for (int i = 0; i < 4; i++) {
                snprintf(it->choice_label[i], sizeof(it->choice_label[i]), "%s", labels[i]);
                it->choice_enabled[i] = 1;
            }
            it->choice_current = (int)cv("sv_difficulty");
            if (it->choice_current < 0 || it->choice_current > 3) it->choice_current = 0;
            snprintf(it->value_text, sizeof(it->value_text), "%s", labels[it->choice_current]);
            break;
        }
        case S_GS_ROUND: it->value = cv("sv_startround"); snprintf(it->value_text, sizeof(it->value_text), "%d", it->value < 1.f ? 1 : (int)it->value); break;
        case S_GS_MAGIC: it->value = cv("sv_magic") != 0.f; break;
        case S_GS_HEADSHOT: it->value = cv("sv_headshotonly") != 0.f; break;
        case S_GS_FAST: it->value = cv("sv_fastrounds") != 0.f; break;
        case S_GS_HORDE: it->value = cv("sv_maxai"); snprintf(it->value_text, sizeof(it->value_text), "%d", (int)it->value); break;
        default: break;
    }
}
static void build_game_settings(void) {
    tm_set_layout(&scr, TM_LAYOUT_RAIL, 0, "");
    tm_set_categories(&scr, NULL, 0, 0);
    tm_set_grid(&scr, 0);
    tm_begin_items(&scr);
    tm_add_item(&scr, TM_HEADER, 0, "GAME SETTINGS", "");
    tm_item *it;
    it = tm_add_item(&scr, TM_CHOICE, S_GS_MODE, "GAME MODE", "CLASSIC: the standard game. GUN GAME: every kill upgrades your weapon. HARDCORE: more damage, no regeneration. WILD WEST: cowboy weapons only. STICKS & STONES: melee and throwables. FEVER: constant frenzy.");
    if (it) fill_game_settings(it);
    it = tm_add_item(&scr, TM_CHOICE, S_GS_DIFFICULTY, "DIFFICULTY", "How hard the zombies hit and how fast they come.");
    if (it) fill_game_settings(it);
    it = tm_add_item(&scr, TM_SLIDER, S_GS_ROUND, "START ROUND", "The round the match begins with.");
    if (it) { it->vmin = 0; it->vmax = 50; it->vstep = 5; fill_game_settings(it); }
    it = tm_add_item(&scr, TM_SWITCH, S_GS_MAGIC, "MAGIC", "Perks, power-ups and the mystery box.");
    if (it) fill_game_settings(it);
    it = tm_add_item(&scr, TM_SWITCH, S_GS_HEADSHOT, "HEADSHOTS ONLY", "Only headshots hurt zombies.");
    if (it) fill_game_settings(it);
    it = tm_add_item(&scr, TM_SWITCH, S_GS_FAST, "FAST ROUNDS", "Rounds with fewer, faster zombies.");
    if (it) fill_game_settings(it);
    it = tm_add_item(&scr, TM_SLIDER, S_GS_HORDE, "HORDE SIZE", "The most zombies alive at the same time.");
    if (it) { it->vmin = 2; it->vmax = 64; it->vstep = 2; fill_game_settings(it); }
    tm_end_items(&scr);
}
static void event_game_settings(const tm_event *ev, int id) {
    if (ev->kind == TM_EV_SWITCH) {
        const float v = ev->value > 0.5f ? 1.f : 0.f;
        if (id == S_GS_MAGIC) Cvar_SetValue("sv_magic", v);
        else if (id == S_GS_HEADSHOT) Cvar_SetValue("sv_headshotonly", v);
        else if (id == S_GS_FAST) Cvar_SetValue("sv_fastrounds", v);
    } else if (ev->kind == TM_EV_SLIDER) {
        if (id == S_GS_ROUND) Cvar_SetValue("sv_startround", ev->value);
        else if (id == S_GS_HORDE) Cvar_SetValue("sv_maxai", ev->value);
    } else if (ev->kind == TM_EV_PICK) {
        if (id == S_GS_MODE && ev->choice >= 0 && ev->choice < 6) Cvar_SetValue("sv_gamemode", game_mode_values[ev->choice]);
        else if (id == S_GS_DIFFICULTY) Cvar_SetValue("sv_difficulty", (float)ev->choice);
    }
}


/* ================= panel helpers ================= */

static void panel_line(const tm_backend *b, int x, int y, int w, const char *label, const char *value, int r, int g, int bl) {
    const int small = scr.text_small;
    ptext(b, x, y, label, small, 150, 150, 160);
    ptext(b, x + w - b->text_width(b->user, value, small), y, value, small, r, g, bl);
}

/* ================= COOPERATIVE (LAN) ================= */

static void panel_lan(void *user, const tm_backend *b, int x, int y, int w, int h) {
    (void)user; (void)h;
    const int pad = scr.pad * 2, line_h = 8 * scr.text_small + scr.pad * 2;
    char ip[64];
    snprintf(ip, sizeof(ip), "%s", Menu_LAN_HasNetwork() ? Menu_LAN_Address() : "NO LOCAL NETWORK");
    b->fill(b->user, x + pad / 2, y + pad, w - pad, 3 * line_h + 4 * scr.pad + 5 * 8 * scr.text_small, 0, 0, 0, 175);
    int ty = y + pad + scr.pad;
    panel_line(b, x + pad, ty, w - 2 * pad, "PLAYER NAME", Menu_LAN_PlayerName(), 255, 255, 0);
    ty += line_h;
    panel_line(b, x + pad, ty, w - 2 * pad, "THIS PHONE", ip, 235, 235, 235);
    ty += line_h + scr.pad;
    tm_draw_wrapped(b, Menu_LAN_Status(), x + pad, ty, w - 2 * pad, scr.text_small, scr.pad / 2, 5, 235, 235, 235);
}
static void build_lan(void) {
    tm_set_layout(&scr, TM_LAYOUT_HUB, 1, "COOPERATIVE");
    tm_set_panel(&scr, panel_lan, NULL);
    tm_set_categories(&scr, NULL, 0, 0);
    tm_begin_items(&scr);
    add_button(S_LAN_CREATE, "CREATE LAN GAME", TM_STYLE_PRIMARY, 1);
    add_button(S_LAN_FIND, "FIND LAN GAMES", TM_STYLE_NORMAL, 1);
    add_button(S_LAN_IP, "CONNECT BY IP", TM_STYLE_NORMAL, 1);
    add_button(S_LAN_NICK, "PLAYER NICK", TM_STYLE_NORMAL, 1);
    add_button(S_LAN_BACK, "BACK", TM_STYLE_NORMAL, 1);
    tm_end_items(&scr);
}
static void event_lan(const tm_event *ev, int id) {
    (void)ev;
    switch (id) {
        case S_LAN_CREATE: Menu_LANCreate_Set(); break;
        case S_LAN_FIND: Menu_LAN_Find_Set(); break;
        case S_LAN_IP: Menu_LAN_RequestIp(); break;
        case S_LAN_NICK: Menu_LAN_RequestPlayerName(); break;
        case S_LAN_BACK: Menu_Main_Set(); break;
        default: break;
    }
}

static void build_lan_create(void) {
    static const char *difficulty[4] = {"NORMAL", "EASY", "HARD", "NIGHTMARE"};
    tm_set_layout(&scr, TM_LAYOUT_RAIL, 0, "");
    tm_set_categories(&scr, NULL, 0, 0);
    tm_set_grid(&scr, 0);
    tm_begin_items(&scr);
    tm_add_item(&scr, TM_HEADER, 0, "CREATE LAN GAME", "");
    tm_item *it = tm_add_item(&scr, TM_ACTION, S_LC_NAME, "SERVER NAME", "The name other phones see when they search for games.");
    if (it) snprintf(it->value_text, sizeof(it->value_text), "%.28s", Menu_LAN_ServerName());
    it = tm_add_item(&scr, TM_ACTION, S_LC_NICK, "PLAYER NICK", "Your name in the game (up to 15 characters).");
    if (it) snprintf(it->value_text, sizeof(it->value_text), "%.15s", Menu_LAN_PlayerName());
    it = tm_add_item(&scr, TM_CHOICE, S_LC_SLOTS, "MAX PLAYERS", "How many players, you included, can be in the game.");
    if (it) {
        const int nslots = NZP_MAX_LAN_PLAYERS - 1;  /* 2..NZP_MAX_LAN_PLAYERS */
        it->choice_count = nslots;
        for (int i = 0; i < nslots; i++) { snprintf(it->choice_label[i], sizeof(it->choice_label[i]), "%d PLAYERS", i + 2); it->choice_enabled[i] = 1; }
        it->choice_current = Menu_LAN_Slots() - 2;
        if (it->choice_current < 0 || it->choice_current > nslots - 1) it->choice_current = nslots - 1;
        snprintf(it->value_text, sizeof(it->value_text), "%d", it->choice_current + 2);
    }
    it = tm_add_item(&scr, TM_CHOICE, S_LC_DIFF, "DIFFICULTY", "How hard the zombies hit and how fast they come.");
    if (it) {
        it->choice_count = 4;
        for (int i = 0; i < 4; i++) { snprintf(it->choice_label[i], sizeof(it->choice_label[i]), "%s", difficulty[i]); it->choice_enabled[i] = 1; }
        it->choice_current = (int)cv("sv_difficulty");
        if (it->choice_current < 0 || it->choice_current > 3) it->choice_current = 0;
        snprintf(it->value_text, sizeof(it->value_text), "%s", difficulty[it->choice_current]);
    }
    it = tm_add_item(&scr, TM_SLIDER, S_LC_ROUND, "START ROUND", "The round the match begins with.");
    if (it) {
        it->vmin = 1; it->vmax = 10; it->vstep = 1;
        it->value = cv("sv_startround") < 1.f ? 1.f : cv("sv_startround");
        snprintf(it->value_text, sizeof(it->value_text), "%d", (int)it->value);
    }
    add_button(S_LC_MAP, "SELECT MAP", TM_STYLE_PRIMARY, 1);
    tm_end_items(&scr);
}
static void event_lan_create(const tm_event *ev, int id) {
    if (ev->kind == TM_EV_ACTION) {
        if (id == S_LC_NAME) Menu_LAN_RequestName();
        else if (id == S_LC_NICK) Menu_LAN_RequestPlayerName();
        else if (id == S_LC_MAP) Menu_LAN_MapSelect();
    } else if (ev->kind == TM_EV_PICK) {
        if (id == S_LC_SLOTS) Menu_LAN_SetSlots(ev->choice + 2);
        else if (id == S_LC_DIFF && ev->choice >= 0 && ev->choice < 4) Cvar_SetValue("sv_difficulty", (float)ev->choice);
    } else if (ev->kind == TM_EV_SLIDER && id == S_LC_ROUND) {
        Cvar_SetValue("sv_startround", ev->value);
    }
}

static void build_lan_find(void) {
    tm_set_layout(&scr, TM_LAYOUT_RAIL, 0, "");
    tm_set_categories(&scr, NULL, 0, 0);
    tm_set_grid(&scr, 0);
    tm_begin_items(&scr);
    tm_add_item(&scr, TM_HEADER, 0, "FIND LAN GAMES", "");
    const int n = Menu_LAN_ListCount();
    for (int i = 0; i < n; i++) {
        char name[20], map[20], addr[36], hint[120];
        int users = 0, maxusers = 0;
        const int ok = Menu_LAN_ListEntry(i, name, sizeof(name), map, sizeof(map), addr, sizeof(addr), &users, &maxusers);
        if (ok) snprintf(hint, sizeof(hint), "Map %s, %s. Tap to join.", map, addr);
        else snprintf(hint, sizeof(hint), "Another game version: both phones need the same build.");
        tm_item *it = tm_add_item(&scr, TM_ACTION, LF_ID + i, name, hint);
        if (!it) break;
        it->enabled = ok;
        snprintf(it->value_text, sizeof(it->value_text), "%d/%d", users, maxusers);
    }
    if (n == 0) {
        const char *msg = Menu_LAN_Searching() ? "Searching the local network..."
            : !Menu_LAN_HasNetwork() ? "Join the host's Wi-Fi network or hotspot first, then search again."
            : "No compatible games found. The host must have opened a lobby on the same network.";
        tm_add_item(&scr, TM_TEXT, 0, msg, "");
    }
    add_button(S_LF_REFRESH, "REFRESH", TM_STYLE_PRIMARY, 1);
    tm_end_items(&scr);
}
static void event_lan_find(const tm_event *ev, int id) {
    if (ev->kind != TM_EV_ACTION) return;
    if (id == S_LF_REFRESH) Menu_LAN_Find_Set();
    else if (id >= LF_ID) Menu_LAN_ConnectIndex(id - LF_ID);
}

static void close_lan_host(void) { Menu_LAN_HostClose(); }
static void panel_lan_host(void *user, const tm_backend *b, int x, int y, int w, int h) {
    (void)user; (void)h;
    const int pad = scr.pad * 2, small = scr.text_small, line_h = 8 * small + scr.pad;
    char line[96];
    b->fill(b->user, x + pad / 2, y + pad, w - pad, h - 2 * pad, 0, 0, 0, 175);
    int ty = y + 2 * pad;
    snprintf(line, sizeof(line), "%.22s", Menu_LAN_ServerName());
    int sc = scr.text_main;                             /* the big lines shrink until they fit the panel */
    while (sc > small && b->text_width(b->user, line, sc) > w - 2 * pad) sc--;
    b->text(b->user, x + pad, ty, line, sc, 255, 255, 0, 255);
    ty += 8 * sc + pad;
    snprintf(line, sizeof(line), "%s:%d", Menu_LAN_Address(), net_hostport);
    sc = scr.text_main;
    while (sc > small && b->text_width(b->user, line, sc) > w - 2 * pad) sc--;
    b->text(b->user, x + pad, ty, line, sc, 245, 245, 245, 255);
    ty += 8 * sc + scr.pad;
    /* Collect everyone first: the header must adapt to how many rows are needed, and the count
     * must be the number connected, not the number that happened to fit on screen. */
    struct { char name[20]; int ready, slot; } pl[16];
    int n = 0;
    for (int i = 0; i < svs.maxclients && n < 16; i++) {
        if (!Menu_LAN_PlayerInfo(i, pl[n].name, sizeof(pl[n].name), &pl[n].ready)) continue;
        pl[n].slot = i;
        n++;
    }
    const int bottom = y + h - 2 * line_h;                       /* last usable y (keeps the footer line) */
    const int hint_h = 3 * (line_h - scr.pad / 2) + scr.pad;      /* worst case for the wrapped hint */
    const int map_h  = line_h + scr.pad;
    const int rows_with_hint = (bottom - (ty + hint_h + map_h)) / line_h;
    if (n <= rows_with_hint)                                     /* enough room: keep the help text */
        ty += tm_draw_wrapped(b, "Others: FIND LAN GAMES, or CONNECT BY IP with this address.", x + pad, ty, w - 2 * pad, small, scr.pad / 2, 3, 150, 150, 160)
              * (line_h - scr.pad / 2) + scr.pad;
    panel_line(b, x + pad, ty, w - 2 * pad, "MAP", Menu_LAN_MapName(), 235, 235, 235);
    ty += map_h;
    int rows_fit = (bottom - ty) / line_h;
    if (rows_fit < 1) rows_fit = 1;
    const int cols = n > rows_fit ? 2 : 1;                       /* too many for one column: use two */
    const int per_col = cols == 2 ? (n + 1) / 2 : (n > 0 ? n : 1);
    const int col_w = (w - 2 * pad) / cols;
    int hidden = 0;
    for (int k = 0; k < n; k++) {
        const int col = k / per_col, row = k % per_col;
        if (row >= rows_fit || col >= cols) { hidden++; continue; }
        if (cols == 2) snprintf(line, sizeof(line), "%d. %.9s", pl[k].slot + 1, pl[k].name);
        else           snprintf(line, sizeof(line), "%d. %s", pl[k].slot + 1, pl[k].name);
        const char * st = cols == 2 ? (pl[k].ready ? "OK" : "...") : (pl[k].ready ? "READY" : "LOADING");
        panel_line(b, x + pad + col * col_w, ty + row * line_h, col_w - (cols == 2 ? pad : 0), line, st,
                   pl[k].ready ? 90 : 255, pl[k].ready ? 210 : 255, pl[k].ready ? 90 : 0);
    }
    if (hidden > 0) snprintf(line, sizeof(line), "CONNECTED %d/%d (+%d MORE)", n, svs.maxclients, hidden);
    else            snprintf(line, sizeof(line), "CONNECTED %d/%d", n, svs.maxclients);
    ptext(b, x + pad, y + h - 2 * pad - 8 * small, line, small, 255, 255, 0);
}
static void build_lan_host(void) {
    tm_set_layout(&scr, TM_LAYOUT_HUB, 1, "LAN LOBBY");
    tm_set_panel(&scr, panel_lan_host, NULL);
    tm_set_categories(&scr, NULL, 0, 0);
    tm_begin_items(&scr);
    add_button(S_LH_START, "START MATCH", TM_STYLE_PRIMARY, 1);
    add_button(S_LH_CLOSE, "CLOSE SERVER", TM_STYLE_DANGER, 1);
    tm_end_items(&scr);
}
static void ask_close_lan_host(void) {
    ask("CLOSE SERVER?", "Every connected player is disconnected and the LAN game ends.", "CLOSE", "KEEP OPEN", close_lan_host);
}
static void event_lan_host(const tm_event *ev, int id) {
    (void)ev;
    if (id == S_LH_START) {
        if (!Menu_LAN_AllReady()) { tm_toast(&scr, "A PLAYER IS STILL LOADING", realtime); Menu_SetSound(MENU_SND_BEEP); }
        else Menu_LAN_HostStart();
    } else if (id == S_LH_CLOSE) ask_close_lan_host();
}

/* ================= CHARACTER BIOS ================= */

static int bio_selected;
static void panel_bios(void *user, const tm_backend *b, int x, int y, int w, int h) {
    (void)user;
    const int pad = scr.pad * 2, small = scr.text_small;
    if (bio_selected < 0 || bio_selected >= Menu_Bios_Count()) bio_selected = 0;
    b->fill(b->user, x + pad / 2, y + pad, w - pad, h - 2 * pad, 0, 0, 0, 175);
    const int ph = h * 55 / 100;
    const int pw = Menu_Bios_DrawPortrait(bio_selected, x + pad, y + 2 * pad, ph);
    const int side = pw > 0 && pw < w * 45 / 100;            /* text beside the picture when it is narrow, else below it */
    int tx = side ? x + pw + 2 * pad : x + pad, ty = y + 2 * pad;
    const int tw = x + w - pad - tx;
    if (!side && pw > 0) ty += ph + pad;
    char name[32];
    upper(name, sizeof(name), Menu_Bios_Name(bio_selected));
    b->text(b->user, tx, ty, name, scr.text_main, 255, 255, 0, 255);
    ty += 8 * scr.text_main + scr.pad;
    ptext(b, tx, ty, Menu_Bios_Map(bio_selected), small, 150, 150, 160);
    ty += 8 * small + pad;
    const int lines = (y + h - 2 * pad - ty) / (8 * small + scr.pad);
    tm_draw_wrapped(b, Menu_Bios_Text(bio_selected), tx, ty, tw, small, scr.pad, lines, 215, 215, 222);
}
static void build_bios(void) {
    tm_set_layout(&scr, TM_LAYOUT_HUB, 1, "CHARACTER BIOS");
    tm_set_panel(&scr, panel_bios, NULL);
    tm_set_categories(&scr, NULL, 0, 0);
    tm_begin_items(&scr);
    add_button(S_BIO_BACK, "BACK", TM_STYLE_NORMAL, 1);
    for (int i = 0; i < Menu_Bios_Count(); i++) {
        char name[32];
        upper(name, sizeof(name), Menu_Bios_Locked(i) ? "???" : Menu_Bios_Name(i));
        add_button(BIO_ID + i, name, i == bio_selected ? TM_STYLE_PRIMARY : TM_STYLE_NORMAL, 1);
    }
    tm_end_items(&scr);
}
static void event_bios(const tm_event *ev, int id) {
    (void)ev;
    if (id == S_BIO_BACK) Menu_Main_Set();
    else if (id >= BIO_ID) bio_selected = id - BIO_ID;
}

/* ================= CREDITS ================= */

static void build_credits(void) {
    tm_set_layout(&scr, TM_LAYOUT_RAIL, 0, "");
    tm_set_categories(&scr, NULL, 0, 0);
    tm_set_grid(&scr, 0);
    tm_begin_items(&scr);
    tm_add_item(&scr, TM_HEADER, 0, "CREDITS", "");
    for (int i = 0; i < Menu_Credits_Count(); i++) {
        tm_add_item(&scr, TM_HEADER, 0, Menu_Credits_Header(i), "");
        tm_item *it = tm_add_item(&scr, TM_TEXT, 0, "", "");
        if (it) it->text = Menu_Credits_Names(i);
    }
    tm_end_items(&scr);
}
static void event_none(const tm_event *ev, int id) { (void)ev; (void)id; }

/* ================= KEY BINDINGS ================= */

typedef struct { const char *label, *command; } bind_def;
static const bind_def bind_defs[] = {
    {"JUMP", "+jump"}, {"SPRINT", "impulse 23"}, {"CHANGE STANCE", "impulse 30"}, {"SWAP WEAPON", "+switch"},
    {"INTERACT", "+use"}, {"RELOAD", "+reload"}, {"MELEE", "+knife"},
    {"SHOOT WEAPON", "+attack"}, {"AIM DOWN SIGHTS", "+aim"}, {"PRIMARY GRENADE", "+grenade"}, {"SECONDARY GRENADE", "impulse 33"}
};
#define NBINDS ((int)(sizeof(bind_defs) / sizeof(bind_defs[0])))
static int bind_dialog, bind_row = -1;

static void bind_unbind(void) {
    if (bind_row >= 0 && bind_row < NBINDS) Menu_UnbindCommand((char *)bind_defs[bind_row].command);
    Menu_Bindings_StopListening();
}
static void bind_cancel(void) { Menu_Bindings_StopListening(); }
static void build_bindings(void) {
    if (bind_dialog && !in_bind) { scr.dialog_open = 0; bind_dialog = 0; }   /* a key arrived (or Back cancelled) */
    tm_set_layout(&scr, TM_LAYOUT_RAIL, 0, "");
    tm_set_categories(&scr, NULL, 0, 0);
    tm_set_grid(&scr, 0);
    tm_begin_items(&scr);
    tm_add_item(&scr, TM_HEADER, 0, "KEY BINDINGS", "");
    for (int i = 0; i < NBINDS; i++) {
        if (i == 7) tm_add_item(&scr, TM_HEADER, 0, "WEAPONS", "");
        tm_item *it = tm_add_item(&scr, TM_ACTION, BIND_ID + i, bind_defs[i].label, "Tap, then press a key or controller button.");
        if (it) snprintf(it->value_text, sizeof(it->value_text), "%s", Menu_Bindings_KeyName((char *)bind_defs[i].command));
    }
    tm_end_items(&scr);
}
static void event_bindings(const tm_event *ev, int id) {
    if (ev->kind != TM_EV_ACTION || id < BIND_ID || id >= BIND_ID + NBINDS) return;
    char message[96];
    bind_row = id - BIND_ID;
    Menu_Bindings_Listen((char *)bind_defs[bind_row].command);
    snprintf(message, sizeof(message), "Press the key or button for %s. Back cancels.", bind_defs[bind_row].label);
    ask("PRESS A KEY", message, "UNBIND", "CANCEL", bind_unbind);
    dialog_cancel = bind_cancel;
    bind_dialog = 1;
}
static void back_bindings(void) { Menu_Bindings_StopListening(); Menu_Bindings_PrevMenu(); }

/* ================= registry and the entry points ================= */

static const screen_def screens[] = {
    {m_main, build_main, event_main, NULL, 1},
    {m_pause, build_pause, event_pause, back_pause, 1},
    {m_stockmaps, build_maps, event_maps, back_maps, 0},
    {m_custommaps, build_maps, event_maps, back_maps, 0},
    {m_lobby, build_lobby, event_lobby, back_lobby, 1},
    {m_gamesettings, build_game_settings, event_game_settings, NULL, 0},
    {m_lan, build_lan, event_lan, NULL, 1},
    {m_lancreate, build_lan_create, event_lan_create, NULL, 0},
    {m_lanfind, build_lan_find, event_lan_find, NULL, 0},
    {m_lanhost, build_lan_host, event_lan_host, ask_close_lan_host, 1},
    {m_bios, build_bios, event_bios, NULL, 1},
    {m_credits, build_credits, event_none, NULL, 0},
    {m_bindings, build_bindings, event_bindings, back_bindings, 0},
};
#define NSCREENS ((int)(sizeof(screens) / sizeof(screens[0])))

static const screen_def *find_screen(int state) {
    for (int i = 0; i < NSCREENS; i++) if (screens[i].state == state) return &screens[i];
    return NULL;
}

int Menu_TouchScreens_Handles(int state) { return find_screen(state) != NULL; }

/* A different screen than last time: nothing of the old one (a dialog, a half gesture, its scroll) is carried over. */
static void enter(int state) {
    if (!scr_ready) { tm_init(&scr); scr_ready = 1; }
    if (state == scr_state) return;
    scr_state = state;
    scr.sheet_item = -1;
    scr.dialog_open = 0;
    scr.mode = 0;
    scr.pressed = -1;
    scr.velocity = 0.f;
    scr.scroll = 0.f;
    scr.focus = -1;
    scr.toast[0] = 0;
    dialog_confirm = NULL;
    dialog_cancel = NULL;
}

static void prepare(const screen_def *def) {
    enter(def->state);
    const float ppmm = VID_PixelsPerMM();
    if (scr.w != vid.width || scr.h != vid.height || scr.ppmm != ppmm) tm_set_screen(&scr, vid.width, vid.height, ppmm);
    tm_set_measure(&scr, backend_width, NULL);
    def->build();
}

void Menu_TouchScreens_Draw(void) {
    const screen_def *def = find_screen(m_state);
    if (!def) return;
    if (def->background) Menu_DrawCustomBackground(true);
    prepare(def);
    tm_update(&scr, realtime);
    tm_draw(&scr, &backend);
}

int Menu_TouchScreens_Finger(int phase, float nx, float ny) {
    const screen_def *def = find_screen(m_state);
    if (!def) return 0;
    prepare(def);                                       /* the rows may have changed since the last frame */
    tm_event ev;
    tm_touch(&scr, (tm_phase)phase, nx * vid.width, ny * vid.height, realtime, &ev);
    const int has_row = ev.kind != TM_EV_NONE && ev.kind != TM_EV_BACK && ev.kind != TM_EV_CATEGORY && ev.kind != TM_EV_RAIL_ACTION && ev.kind != TM_EV_DIALOG;
    const int id = has_row && ev.item >= 0 && ev.item < scr.item_count ? scr.items[ev.item].id : 0;
    switch (ev.kind) {
        case TM_EV_BACK: Menu_SetSound(MENU_SND_NAVIGATE); if (def->back) def->back(); else Menu_SetPreviousMenu(); break;
        case TM_EV_DIALOG:
            if (ev.choice == 1 && dialog_confirm) { void (*go)(void) = dialog_confirm; dialog_confirm = NULL; dialog_cancel = NULL; go(); }
            else { void (*stop)(void) = dialog_cancel; dialog_confirm = NULL; dialog_cancel = NULL; if (stop) stop(); }
            break;
        case TM_EV_DISABLED:
            Menu_SetSound(MENU_SND_BEEP);
            if (ev.item >= 0 && ev.item < scr.item_count && scr.items[ev.item].hint[0]) tm_toast(&scr, scr.items[ev.item].hint, realtime);
            break;
        case TM_EV_NONE: break;
        default:
            Menu_SetSound(ev.kind == TM_EV_CATEGORY ? MENU_SND_NAVIGATE : MENU_SND_ENTER);
            def->event(&ev, id);
            break;
    }
    return 1;
}

int Menu_TouchScreens_Key(int key) {
    const screen_def *def = find_screen(m_state);
    if (!def || !scr_ready) return 0;
    if (key != MENU_KEY_BACK && key != K_ESCAPE) return 0;
    if (tm_back(&scr)) return 1;                        /* closes a dialog or a sheet first */
    if (def->back) { def->back(); return 1; }
    return 0;                                           /* the menu system's own Back handling */
}
#endif
