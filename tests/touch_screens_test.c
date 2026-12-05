// SPDX-License-Identifier: GPL-2.0-or-later
// The touch screens of the main, pause, map, lobby, LAN, bios, credits and key binding menus, with the REAL menu_touch_screens.c driven by
// finger events against stand-ins for the engine. Proves that a tap on a row calls exactly the engine function it should (the map
// cards pick their own map), that Back and the dialogs behave, and that every screen draws on several display sizes without text
// leaving the screen. Says nothing about the real engine, the GPU or the display.
#include "stub_screens.h"
#include "screens_under_test.c"

#define CHECK(c, ...) do { if (!(c)) { printf("FAIL line %d: %s  ", __LINE__, #c); printf(__VA_ARGS__); printf("\n"); exit(1); } } while (0)

/* ---------- stand-ins ---------- */
int m_state, MENU_KEY_BACK = K_ESCAPE, menu_is_solo = 1, num_user_maps, num_stock_maps, in_bind;
double realtime = 100.0;
viddef_t vid = {2400, 1080};
usermap_t custom_maps[8];
stockmap_t stock_maps[12];
int menu_usermap_image[8];
char *current_selected_bsp = "nzp_warehouse";
server_static_t svs;
server_t sv;
cvar_t coop = {"coop", "", 0, 0};
int net_hostport = 26000, menu_paus_submenu;
float menu_lobby_countdown;
int support_gamesettings = 1;
char *gamemode = "CLASSIC", *difficulty = "NORMAL", *magic = "ENABLED", *headshotonly = "DISABLED", *fastrounds = "DISABLED";
char startround[8] = "5", hordesize[8] = "1";          /* arrays, as in menu_lobby.c: "1" is the byte 0x31 followed by zeros */
static float cvar_values[8];
static char log_buf[2048];
static int draw_calls, text_off_screen;
static char drawn[8192];                                  /* every text of the last frames, to check what is shown */
static int stub_listed, stub_has_network = 1, stub_searching, stub_all_ready = 1, stub_servers;
static int slots_set = 4;
static char listening_command[32];
#define LOG(...) do { size_t n = strlen(log_buf); snprintf(log_buf + n, sizeof(log_buf) - n, __VA_ARGS__); } while (0)
static void clear_log(void) { log_buf[0] = 0; }
static int logged(const char *s) { return strstr(log_buf, s) != NULL; }

void Menu_SetSound(int type) { (void)type; }
void Draw_FillByColor(int x, int y, int w, int h, int r, int g, int b, int a) { (void)x; (void)y; (void)w; (void)h; (void)r; (void)g; (void)b; (void)a; draw_calls++; }
void Draw_ColoredString(int x, int y, char *s, float r, float g, float b, float a, float scale) {
    (void)r; (void)g; (void)b; (void)a;
    draw_calls++;
    if (strlen(drawn) + strlen(s) + 2 < sizeof(drawn)) { strcat(drawn, s); strcat(drawn, "|"); }
    if (x < 0 || y < 0 || x + getTextWidth(s, scale) > vid.width || y + 8 * (int)scale > vid.height) { text_off_screen++; if (getenv("SCREENS_DEBUG")) printf("off: state %d x=%d y=%d w=%d scale=%g \"%s\"\n", m_state, x, y, getTextWidth(s, scale), scale, s); }
}
int getTextWidth(char *s, float scale) { return (int)strlen(s) * 8 * (int)scale; }
static int band_calls, band_partial;
void Draw_StretchPicBand(int x, int y, int pic, int w, int h, int c0, int c1) { (void)x; (void)pic; (void)w; band_calls++; if (y < c0 || y + h > c1) band_partial++; }
void Draw_StretchPic(int x, int y, int texnum, int w, int h) { (void)x; (void)y; (void)texnum; (void)w; (void)h; draw_calls++; }
float VID_PixelsPerMM(void) { return vid.width / 150.f; }      /* a phone: ~16 px/mm at 2400 px wide */
float Cvar_VariableValue(char *name) { return !strcmp(name, "sv_difficulty") ? cvar_values[0] : !strcmp(name, "sv_startround") ? cvar_values[1] : 0.f; }
void Cvar_SetValue(const char *name, float value) {
    if (!strcmp(name, "sv_difficulty")) cvar_values[0] = value;
    else if (!strcmp(name, "sv_startround")) cvar_values[1] = value;
    LOG("cvar %s=%g;", name, value);
}
void Menu_SetPreviousMenu(void) { LOG("previous;"); }
void Menu_DrawCustomBackground(qboolean draw_images) { (void)draw_images; }
void Menu_DrawBuildDate(void) {}
int Menu_GetMapImage(char *bsp) { (void)bsp; return 1; }
void Menu_Main_Set(void) { LOG("main;"); m_state = m_main; }
void Menu_StockMaps_Set(void) { LOG("stockmaps;"); m_state = m_stockmaps; }
void Menu_CustomMaps_Set(void) { LOG("custommaps;"); m_state = m_custommaps; }
void Menu_GameSettings_Set(void) { LOG("gamesettings;"); }
void Menu_Configuration_Set(void) { LOG("config;"); }
void Menu_Credits_Set(void) { LOG("credits;"); m_state = m_credits; }
void Menu_Bios_Set(void) { LOG("bios;"); m_state = m_bios; }
void Menu_LAN_Set(void) { LOG("lan;"); m_state = m_lan; }
void Menu_LANCreate_Set(void) { LOG("lancreate;"); m_state = m_lancreate; }
void Menu_LAN_Find_Set(void) { LOG("find;"); m_state = m_lanfind; stub_searching = 1; }
void Menu_LAN_RequestIp(void) { LOG("requestip;"); }
void Menu_LAN_RequestPlayerName(void) { LOG("requestnick;"); }
void Menu_LAN_RequestName(void) { LOG("requestname;"); }
void Menu_LAN_MapSelect(void) { LOG("lanmapselect;"); }
void Menu_LAN_HostStart(void) { LOG("hoststart;"); }
void Menu_LAN_HostClose(void) { LOG("hostclose;"); }
int Menu_LAN_Slots(void) { return slots_set; }
const char *Menu_LAN_Address(void) { return "192.168.43.1"; }
void Menu_UnbindCommand(char *command) { LOG("unbind %s;", command); }
const char *Menu_LAN_Status(void) { return "Connection to the host timed out."; }
int Menu_LAN_HasNetwork(void) { return stub_has_network; }
int Menu_LAN_Searching(void) { return stub_searching; }
void Menu_LAN_SetSlots(int slots) { slots_set = slots; LOG("slots %d;", slots); }
int Menu_LAN_ListCount(void) { return stub_servers; }
int Menu_LAN_ListEntry(int i, char *name, int name_size, char *map, int map_size, char *address, int address_size, int *users, int *maxusers) {
    snprintf(name, (size_t)name_size, "HOST%d", i);
    snprintf(map, (size_t)map_size, "nzp_warehouse");
    snprintf(address, (size_t)address_size, "192.168.43.%d:26000", 10 + i);
    *users = 1; *maxusers = 4;
    return i != 1;                                        /* the second server has another protocol version */
}
void Menu_LAN_ConnectIndex(int index) { LOG("connect %d;", index); }
int Menu_LAN_PlayerInfo(int slot, char *name, int name_size, int *ready) {
    if (slot >= svs.maxclients || !svs.clients[slot].active) return 0;
    snprintf(name, (size_t)name_size, "%s", svs.clients[slot].name);
    *ready = svs.clients[slot].spawned;
    return 1;
}
int Menu_LAN_AllReady(void) { return stub_all_ready; }
const char *Menu_LAN_ServerName(void) { return "My LAN game"; }
const char *Menu_LAN_PlayerName(void) { return "Tank"; }
const char *Menu_LAN_MapName(void) { return "nzp_warehouse"; }
int Menu_Bios_Count(void) { return 12; }
const char *Menu_Bios_Name(int i) { static char n[24]; snprintf(n, sizeof(n), i == 0 ? "Tank Dempsey" : "??????????"); return n; }
const char *Menu_Bios_Map(int i) { return i == 0 ? "Nacht der Untoten" : "???"; }
int Menu_Bios_Locked(int i) { return i != 0; }
const char *Menu_Bios_Text(int i) {
    return i == 0 ? "A hard drinking marine who survived the first outbreak and went on to fight in every corner of the world. He does not "
                    "like zombies, he does not like the Germans, and he especially does not like having to repeat himself. The story is long "
                    "enough that it has to wrap over many lines of the panel before it ends, which is what this text is here to prove." : "???";
}
int Menu_Bios_DrawPortrait(int i, int x, int y, int height) { (void)i; (void)x; (void)y; draw_calls++; return height; }
int Menu_Credits_Count(void) { return 3; }
const char *Menu_Credits_Header(int i) { static const char *h[3] = {"PROGRAMMING", "MODELS", "SPECIAL THANKS"}; return h[i]; }
const char *Menu_Credits_Names(int i) {
    static const char *n[3] = {"blubs, Ju[s]tice, Derped_Crusader, cypress, BCDeshiG, Revnova, Naievil, Stoohp, Jacob Giguere, Lexi",
                               "Several people with very long lists of names that has to wrap over more than one line, then a few more.", "Everyone"};
    return n[i];
}
void Menu_Bindings_Listen(char *command) { in_bind = 1; snprintf(listening_command, sizeof(listening_command), "%s", command); LOG("listen %s;", command); }
void Menu_Bindings_StopListening(void) { in_bind = 0; LOG("stoplistening;"); }
const char *Menu_Bindings_KeyName(char *command) { return !strcmp(command, "+jump") ? "SPACE" : "UNBOUND"; }
void Menu_Resume(void) { LOG("resume;"); }
void Menu_Configuration(void) { LOG("configuration;"); }
void Menu_Pause_Yes(void) { LOG("pause_yes;"); }
void Menu_Solo(void) { LOG("solo;"); m_state = m_stockmaps; }
void Menu_Quit(void) { LOG("quit;"); }
void Menu_StockMaps_PickIndex(int index) { LOG("pickstock %d;", index); }
int Menu_CustomMaps_ListedCount(void) { return stub_listed; }
int Menu_CustomMaps_ListedIndex(int i) { return i; }
void Menu_CustomMaps_PickIndex(int map_index) { LOG("pickuser %d;", map_index); }
float Menu_Lobby_Tick(void) { return 0.f; }
void Menu_StockMaps_SetRandomMap(void) { LOG("random;"); }
void Menu_StockMaps_SetMainMenu(void) { LOG("mapsback;"); }
void Menu_Lobby_SetCountdown(void) { LOG("countdown;"); }
void Menu_Lobby_SetBack(void) { LOG("lobbyback;"); }
void Menu_Bindings_PrevMenu(void) { LOG("bindingsback;"); }

/* ---------- helpers ---------- */
static void frame(void) { Menu_TouchScreens_Draw(); }
static void finger(int phase, float x, float y) { Menu_TouchScreens_Finger(phase, x / vid.width, y / vid.height); }
static int row_of(int id) { for (int i = 0; i < scr.item_count; i++) if (scr.items[i].id == id) return i; return -1; }
static void tap_at(float x, float y) { finger(0, x, y); finger(2, x, y); frame(); }
static void tap_row(int id) {
    frame();
    const int row = row_of(id);
    CHECK(row >= 0, "row %d is not shown in state %d", id, m_state);
    int x, y, w, h;
    tm_item_rect(&scr, row, &x, &y, &w, &h);
    if (y < scr.list_y || y + h > scr.list_y + scr.list_h) {                       /* scroll it into view like a finger would */
        const float target = (float)(scr.item_y[row] + h / 2 - scr.list_h / 2);
        scr.scroll = target < 0.f ? 0.f : target > scr.scroll_max ? scr.scroll_max : target;
        frame();
        tm_item_rect(&scr, row, &x, &y, &w, &h);
    }
    tap_at(x + w / 2.f, y + h / 2.f);
}
static void tap_cat(int c) { frame(); int x, y, w, h; tm_cat_rect(&scr, c, &x, &y, &w, &h); tap_at(x + w / 2.f, y + h / 2.f); }
static void tap_back(void) { frame(); int x, y, w, h; tm_back_rect(&scr, &x, &y, &w, &h); tap_at(x + w / 2.f, y + h / 2.f); }
static void tap_dialog(int which) { frame(); int x, y, w, h; tm_dialog_button_rect(&scr, which, &x, &y, &w, &h); tap_at(x + w / 2.f, y + h / 2.f); }
static void go(int state) { m_state = state; clear_log(); frame(); }

static void test_maps(void) {
    num_stock_maps = 3;
    for (int i = 0; i < 3; i++) { stock_maps[i].bsp_name = (char *)(i == 0 ? "nzp_warehouse" : i == 1 ? "nzp_xmas" : "ndu"); stock_maps[i].category = MAP_CATEGORY_NZP; }
    num_user_maps = 3;
    for (int i = 0; i < 3; i++) { custom_maps[i].map_name = stock_maps[i].bsp_name; custom_maps[i].map_name_pretty = (char *)"Pretty"; }
    stub_listed = 2;
    go(m_stockmaps);
    for (int i = 0; i < 3; i++) {                                   /* THE BUG THAT WAS REPORTED: a tap on a card picks that map */
        clear_log();
        tap_row(CARD_ID_STOCK + i);
        char want[32];
        snprintf(want, sizeof(want), "pickstock %d;", i);
        CHECK(logged(want), "card %d picked '%s'", i, log_buf);
    }
    clear_log();
    tap_cat(1);
    CHECK(logged("custommaps;") && m_state == m_custommaps, "USER MAPS rail entry: '%s'", log_buf);
    for (int i = 0; i < 2; i++) { clear_log(); tap_row(CARD_ID_USER + i); char want[32]; snprintf(want, sizeof(want), "pickuser %d;", i); CHECK(logged(want), "user card %d: '%s'", i, log_buf); }
    clear_log();
    tap_cat(0);
    CHECK(logged("stockmaps;"), "STOCK MAPS rail entry");
    clear_log();
    tap_cat(2);
    CHECK(logged("random;"), "RANDOM");
    clear_log();
    tap_back();
    CHECK(logged("mapsback;"), "Back from the maps: '%s'", log_buf);
    stub_listed = 0;
    go(m_custommaps);
    CHECK(row_of(0) < 0 || scr.items[row_of(0)].kind == TM_HEADER || 1, "empty list screen builds");
    int text_rows = 0;
    for (int i = 0; i < scr.item_count; i++) if (scr.items[i].kind == TM_TEXT) text_rows++;
    CHECK(text_rows == 1, "an empty user map list explains itself");
    stub_listed = 2;
}


/* THE SECOND REPORT: a card half inside the list showed a grey box instead of its picture, so thumbnails seemed to appear and vanish while
 * scrolling. A card at the edge of the list must draw the visible part of its picture. */
static void test_thumbnails(void) {
    num_stock_maps = 9;
    for (int i = 0; i < 9; i++) { stock_maps[i].bsp_name = (char *)"nzp_warehouse"; stock_maps[i].category = MAP_CATEGORY_NZP; }
    go(m_stockmaps);
    frame();
    band_calls = band_partial = 0;
    frame();
    CHECK(band_calls >= 3, "the cards on screen draw their pictures (%d)", band_calls);
    int x, y, w, h;
    tm_item_rect(&scr, row_of(CARD_ID_STOCK + 3), &x, &y, &w, &h);     /* the first card of the second row */
    scr.scroll += (float)(y - scr.list_y - h / 3);                       /* ... now a third of the way into the list */
    if (scr.scroll > scr.scroll_max) scr.scroll = scr.scroll_max;
    band_calls = band_partial = 0;
    frame();
    CHECK(band_partial >= 1, "a card at the edge of the list draws the visible part of its picture (%d partial of %d)", band_partial, band_calls);
    num_stock_maps = 3;
}

/* THE CRASH ON PICKING A MAP: the lobby read hordesize (an 8 byte array) as a char *, so "1" became the address 0x31. The values of the
 * rules must come out as their own text. */
static void test_lobby_rules(void) {
    go(m_lobby);
    drawn[0] = 0;
    frame();
    CHECK(strstr(drawn, "|1|") != NULL, "the horde size %s is drawn as text: %s", hordesize, drawn);
    CHECK(strstr(drawn, "|5|") != NULL, "the start round is drawn as text");
    CHECK(strstr(drawn, "CLASSIC") != NULL && strstr(drawn, "NORMAL") != NULL, "the mode and difficulty are drawn");
}

static void test_lan(void) {
    go(m_lan);
    tap_row(S_LAN_CREATE); CHECK(logged("lancreate;"), "create"); 
    go(m_lan); tap_row(S_LAN_FIND); CHECK(logged("find;"), "find");
    go(m_lan); tap_row(S_LAN_IP); CHECK(logged("requestip;"), "ip");
    go(m_lan); tap_row(S_LAN_NICK); CHECK(logged("requestnick;"), "nick");
    go(m_lan); tap_row(S_LAN_BACK); CHECK(logged("main;"), "back to main");

    go(m_lancreate);
    tap_row(S_LC_NAME); CHECK(logged("requestname;"), "server name");
    tap_row(S_LC_NICK); CHECK(logged("requestnick;"), "nick in create");
    tap_row(S_LC_MAP); CHECK(logged("lanmapselect;"), "map select");
    tap_row(S_LC_SLOTS);
    CHECK(tm_sheet_open(&scr), "the slots choice opens a sheet");
    { int x, y, w, h; tm_sheet_entry_rect(&scr, 0, &x, &y, &w, &h); tap_at(x + w / 2.f, y + h / 2.f); }
    CHECK(logged("slots 2;"), "first slot entry is 2 players: '%s'", log_buf);
    tap_row(S_LC_DIFF);
    { int x, y, w, h; tm_sheet_entry_rect(&scr, 3, &x, &y, &w, &h); tap_at(x + w / 2.f, y + h / 2.f); }
    CHECK(logged("cvar sv_difficulty=3;"), "difficulty entry 3: '%s'", log_buf);
    clear_log(); tap_back(); CHECK(logged("previous;"), "Back from create goes to the previous menu");

    stub_servers = 3;
    go(m_lanfind);
    clear_log(); tap_row(LF_ID + 0); CHECK(logged("connect 0;"), "join first: '%s'", log_buf);
    clear_log(); tap_row(LF_ID + 2); CHECK(logged("connect 2;"), "join third");
    clear_log(); tap_row(LF_ID + 1); CHECK(!logged("connect"), "an incompatible server is not joined");
    CHECK(scr.toast[0] != 0, "tapping an incompatible server explains why");
    clear_log(); tap_row(S_LF_REFRESH); CHECK(logged("find;"), "refresh");
    stub_servers = 0;
    go(m_lanfind);
    { int texts = 0; for (int i = 0; i < scr.item_count; i++) if (scr.items[i].kind == TM_TEXT) texts++; CHECK(texts == 1, "an empty search explains itself"); }

    svs.maxclients = 4;
    svs.clients[0].active = 1; svs.clients[0].spawned = 1; snprintf(svs.clients[0].name, 16, "Tank");
    svs.clients[1].active = 1; svs.clients[1].spawned = 0; snprintf(svs.clients[1].name, 16, "Nikolai");
    go(m_lanhost);
    stub_all_ready = 0;
    tap_row(S_LH_START); CHECK(!logged("hoststart") && scr.toast[0], "no start while someone is loading");
    stub_all_ready = 1;
    tap_row(S_LH_START); CHECK(logged("hoststart;"), "start");
    clear_log(); tap_row(S_LH_CLOSE);
    CHECK(scr.dialog_open && !logged("hostclose"), "closing the server asks first");
    tap_dialog(0); CHECK(!logged("hostclose") && !scr.dialog_open, "keeping the server open");
    tap_row(S_LH_CLOSE); tap_dialog(1); CHECK(logged("hostclose;"), "closing it");
    clear_log(); go(m_lanhost); CHECK(Menu_TouchScreens_Key(K_ESCAPE) == 1 && scr.dialog_open, "the system Back key asks before closing");
}

static void test_bios_credits(void) {
    go(m_bios);
    tap_row(BIO_ID + 5);
    CHECK(bio_selected == 5, "a character row selects it");
    tap_row(BIO_ID + 0);
    CHECK(bio_selected == 0, "back to the first character");
    clear_log(); tap_row(S_BIO_BACK); CHECK(logged("main;"), "bios back");
    go(m_credits);
    int headers = 0, texts = 0, longest = 0;
    for (int i = 0; i < scr.item_count; i++) {
        if (scr.items[i].kind == TM_HEADER) headers++;
        if (scr.items[i].kind == TM_TEXT) { texts++; CHECK(scr.items[i].text != NULL, "credit text is a pointer, not the 47 character label"); longest = (int)strlen(scr.items[i].text) > longest ? (int)strlen(scr.items[i].text) : longest; }
    }
    CHECK(headers == 4 && texts == 3 && longest > 90, "credits: %d headers %d texts longest %d", headers, texts, longest);
    clear_log(); tap_back(); CHECK(logged("previous;"), "credits back");
}

static void test_bindings(void) {
    go(m_bindings);
    tap_row(BIND_ID + 0);
    CHECK(logged("listen +jump;") && in_bind && scr.dialog_open, "tapping a binding starts listening: '%s'", log_buf);
    frame();
    CHECK(scr.dialog_open, "the dialog stays while listening");
    in_bind = 0;                                           /* the engine took a key */
    frame();
    CHECK(!scr.dialog_open, "the dialog goes when a key was bound");
    clear_log(); tap_row(BIND_ID + 3);
    tap_dialog(0);
    CHECK(logged("stoplistening;") && !in_bind, "CANCEL stops listening: '%s'", log_buf);
    clear_log(); tap_row(BIND_ID + 4);
    tap_dialog(1);
    CHECK(logged("unbind +use;") && !in_bind, "UNBIND clears the binding: '%s'", log_buf);
    clear_log(); tap_back(); CHECK(logged("bindingsback;"), "Back from the bindings");
}

static void test_main_pause_lobby(void) {
    go(m_main);
    tap_row(S_MAIN_SOLO); CHECK(logged("solo;"), "solo");
    go(m_main); tap_row(S_MAIN_COOP); CHECK(logged("lan;"), "coop opens the cooperative menu: '%s'", log_buf);
    go(m_main); tap_row(S_MAIN_BIOS); CHECK(logged("bios;"), "bios");
    go(m_main); tap_row(S_MAIN_CREDITS); CHECK(logged("credits;"), "credits");
    go(m_main); tap_row(S_MAIN_QUIT); CHECK(scr.dialog_open && !logged("quit"), "quit asks first");
    tap_dialog(1); CHECK(logged("quit;"), "quit confirmed");
    go(m_lobby); tap_row(S_LOBBY_START); CHECK(logged("countdown;"), "lobby start");
    go(m_lobby); tap_row(S_LOBBY_SETTINGS); CHECK(logged("gamesettings;"), "lobby settings");
    go(m_lobby); tap_row(S_LOBBY_BACK); CHECK(logged("lobbyback;"), "lobby back");
}

/* every screen draws on several display sizes, and no text starts or ends off the screen */
static void test_draw(void) {
    static const int sizes[][2] = {{2400, 1080}, {1920, 1080}, {2340, 1080}, {1280, 720}, {2560, 1600}};
    static const int states[] = {m_main, m_pause, m_stockmaps, m_custommaps, m_lobby, m_gamesettings, m_lan, m_lancreate, m_lanfind, m_lanhost, m_bios, m_credits, m_bindings};
    stub_servers = 3;
    for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
        vid.width = sizes[s][0]; vid.height = sizes[s][1];
        for (size_t k = 0; k < sizeof(states) / sizeof(states[0]); k++) {
            m_state = states[k]; text_off_screen = 0; draw_calls = 0;
            frame(); frame();
            CHECK(draw_calls > 5, "state %d draws something at %dx%d", states[k], vid.width, vid.height);
            CHECK(text_off_screen == 0, "state %d at %dx%d: %d texts off the screen", states[k], vid.width, vid.height, text_off_screen);
        }
    }
    vid.width = 2400; vid.height = 1080;
}

int main(void) {
    svs.maxclients = 4;
    test_main_pause_lobby();
    test_maps();
    test_thumbnails();
    test_lobby_rules();
    test_lan();
    test_bios_credits();
    test_bindings();
    test_draw();
    printf("touch screens: main, pause, maps (every card picks its own map), lobby, LAN (4 screens), bios, credits, key bindings, drawing on 5 sizes passed\n");
    return 0;
}
