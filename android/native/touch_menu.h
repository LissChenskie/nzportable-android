// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
/* Touch-first settings screen: a category rail on the left, a scrollable list of large rows on the right, a sheet for picking
 * one of several values, and an info line at the bottom.
 *
 * This file is the whole screen minus the engine: layout (in millimetres, so a row is as tall under the thumb on every phone),
 * scrolling with momentum, the gesture rules (a tap fires on RELEASE, a drag scrolls and never fires, a slider follows the
 * finger), hit-testing and drawing through a small backend. The engine side (menu_touch_settings.c) fills the items from the
 * game's cvars and applies the events. No game or GL/Vulkan dependency, so tests/test_touch_menu.c runs it on the host and can
 * render every state to a picture. */

#define TM_MAX_ITEMS 288                /* up to 256 user maps plus headers and buttons */
#define TM_MAX_CATS 8
#define TM_MAX_CHOICES 16

typedef enum {
    TM_HEADER, TM_SWITCH, TM_CHOICE, TM_SLIDER, TM_ACTION, TM_INFO,
    TM_BUTTON,   /* a big button: in a hub the main way to act; style 0 normal, 1 primary, 2 danger */
    TM_TEXT,     /* a paragraph, wrapped to the width, not interactive */
    TM_CARD      /* a picture with a title (a map); laid out in a grid when grid_cols > 0 */
} tm_kind;
/* RAIL: category rail on the left, one scrolling list on the right (settings, lists, maps).
 * HUB: a column of big buttons on the left and a free area on the right for the engine's art or an info panel. */
typedef enum { TM_LAYOUT_RAIL, TM_LAYOUT_HUB } tm_layout;
#define TM_STYLE_NORMAL 0
#define TM_STYLE_PRIMARY 1
#define TM_STYLE_DANGER 2

typedef struct {
    tm_kind kind;
    int id;                         /* the engine's identifier of the setting */
    char label[48];
    char hint[320];                 /* shown in the info line when the row was touched */
    char value_text[48];            /* right side of a choice / action / slider row */
    int enabled;                    /* 0: dimmed; a tap shows the hint instead of acting */
    float value, vmin, vmax, vstep; /* switch: 0/1; slider */
    int choice_count, choice_current;
    char choice_label[TM_MAX_CHOICES][32];
    unsigned char choice_enabled[TM_MAX_CHOICES];
    int image;                      /* TM_CARD: the engine's image id, < 0 none */
    char badge[24];                 /* TM_CARD: a small label on the picture */
    int style;                      /* TM_BUTTON */
    const char *text;               /* TM_TEXT: the paragraph when it is longer than label (credits, bios); must stay valid for the
                                     * frame (a literal or a static buffer). NULL: the label is the paragraph. */
} tm_item;

typedef enum {
    TM_EV_NONE, TM_EV_BACK, TM_EV_CATEGORY, TM_EV_SWITCH, TM_EV_SLIDER, TM_EV_PICK, TM_EV_ACTION, TM_EV_DISABLED,
    TM_EV_CARD,         /* a card was tapped (item) */
    TM_EV_RAIL_ACTION,  /* a rail entry marked as an action was tapped (item = its index) */
    TM_EV_DIALOG        /* the dialog closed: choice 1 = the confirm button, 0 = cancel */
} tm_event_kind;

typedef struct {
    tm_event_kind kind;
    int item;       /* item index (TM_EV_CATEGORY: category index) */
    int choice;     /* TM_EV_PICK: chosen entry */
    float value;    /* TM_EV_SLIDER: snapped value; TM_EV_SWITCH: new state 0/1 */
    int commit;     /* TM_EV_SLIDER: 1 when the finger lifted (save now) */
} tm_event;

typedef enum { TM_DOWN, TM_MOVE, TM_UP, TM_CANCEL } tm_phase;

typedef struct {
    void *user;
    void (*fill)(void *user, int x, int y, int w, int h, int r, int g, int b, int a);
    void (*text)(void *user, int x, int y, const char *s, int scale, int r, int g, int b, int a);
    int (*text_width)(void *user, const char *s, int scale);
    void (*pic)(void *user, int image, int x, int y, int w, int h);   /* optional: NULL draws a placeholder */
    /* optional: the picture w x h at x, y, only the part between clip_y0 and clip_y1 (a card at the edge of a scrolling list). Without it a
     * card shows its picture only while it is fully inside the list. */
    void (*pic_clipped)(void *user, int image, int x, int y, int w, int h, int clip_y0, int clip_y1);
} tm_backend;

typedef struct {
    int w, h;
    float ppmm;                     /* physical pixels per millimetre */
    /* metrics (pixels), see tm_set_screen */
    int pad, slop, rail_w, back_h, cat_h, title_h, info_h, row_h, slider_h, header_h, sheet_row_h, sheet_title_h;
    int text_main, text_small, text_title;
    int list_x, list_y, list_w, list_h;

    int cat_count, cat_current;
    char cat_name[TM_MAX_CATS][24];
    int item_count;
    tm_item items[TM_MAX_ITEMS];
    int item_x[TM_MAX_ITEMS], item_y[TM_MAX_ITEMS], item_w[TM_MAX_ITEMS], item_h[TM_MAX_ITEMS];
    int content_h;

    tm_layout layout;
    int transparent;                /* the engine's background shows through (hub over the main menu art) */
    char title[48];                 /* hub: heading above the buttons */
    int hub_w;                      /* hub: width of the button column */
    int grid_cols, card_h;          /* cards flow into this many columns when grid_cols > 0 */
    unsigned char rail_action[TM_MAX_CATS];
    void (*panel)(void *user, const tm_backend *b, int x, int y, int w, int h);   /* hub: draws the free area */
    void *panel_user;
    int (*measure)(void *user, const char *s, int scale);                         /* text width for wrapping; NULL: estimate */
    void *measure_user;

    int dialog_open, dialog_danger;
    char dialog_title[64], dialog_message[320], dialog_ok[24], dialog_cancel[24];

    float scroll, scroll_max, velocity;
    double now;

    int mode;                       /* current gesture */
    int pressed;                    /* item / category / sheet entry under the finger, -1 none */
    float down_x, down_y, down_scroll, last_y, slider_last;
    double down_t, last_t;
    int ignore_tap;
    int focus;                      /* item whose hint is shown, -1 none */

    int sheet_item;                 /* item whose choices are open, -1 none */
    float sheet_scroll, sheet_scroll_max;

    char toast[96];
    double toast_until;
} tm_state;

void tm_init(tm_state *s);
void tm_set_screen(tm_state *s, int width, int height, float pixels_per_mm);
/* Layout and screen-wide options; call before tm_end_items. Resets the scroll when the layout changes. */
void tm_set_layout(tm_state *s, tm_layout layout, int transparent, const char *title);
void tm_set_grid(tm_state *s, int columns);
void tm_set_rail_action(tm_state *s, int index, int is_action);
void tm_set_panel(tm_state *s, void (*panel)(void *, const tm_backend *, int, int, int, int), void *user);
void tm_set_measure(tm_state *s, int (*measure)(void *, const char *, int), void *user);
/* A modal question with two buttons; the answer arrives as TM_EV_DIALOG. Back cancels it. */
void tm_dialog_open(tm_state *s, const char *title, const char *message, const char *ok, const char *cancel, int danger);
int tm_dialog_is_open(const tm_state *s);
void tm_dialog_button_rect(const tm_state *s, int which, int *x, int *y, int *w, int *h);   /* 0 cancel, 1 confirm */
void tm_hub_panel_rect(const tm_state *s, int *x, int *y, int *w, int *h);
/* Installs the language translator (the engine's I18N_Translate); NULL leaves texts as they are. */
void tm_set_translator(const char *(*fn)(const char *));
int tm_wrap_count(const tm_state *s, const char *text, int scale, int width);
/* Draws a paragraph word-wrapped to `width` (for the free panel of a hub). At most max_lines lines (the last ends in ".." when text
 * was left); a line that would leave the screen is not drawn. Returns the number of lines drawn. */
int tm_draw_wrapped(const tm_backend *b, const char *text, int x, int y, int width, int scale, int line_gap, int max_lines,
                    int r, int g, int bl);
void tm_set_categories(tm_state *s, const char *const *names, int count, int current);

/* Rebuild the item list every frame (cheap); scroll, gesture and sheet state live in the state, not in the items. */
void tm_begin_items(tm_state *s);
tm_item *tm_add_item(tm_state *s, tm_kind kind, int id, const char *label, const char *hint);
void tm_end_items(tm_state *s);

/* Input: one finger at a time, times in seconds. Returns 1 and fills *ev when something happened. */
int tm_touch(tm_state *s, tm_phase phase, float x, float y, double t, tm_event *ev);
void tm_update(tm_state *s, double t);      /* momentum, toast */
int tm_back(tm_state *s);                   /* Back key: closes the sheet; returns 1 if it did something */
void tm_toast(tm_state *s, const char *text, double t);
void tm_select_category(tm_state *s, int index);
int tm_sheet_open(const tm_state *s);

void tm_draw(const tm_state *s, const tm_backend *b);

/* Geometry for the glue and the tests (screen pixels). */
void tm_item_rect(const tm_state *s, int index, int *x, int *y, int *w, int *h);
void tm_back_rect(const tm_state *s, int *x, int *y, int *w, int *h);
void tm_cat_rect(const tm_state *s, int index, int *x, int *y, int *w, int *h);
void tm_slider_track(const tm_state *s, int index, int *x0, int *x1, int *y);
/* Rectangle of an entry of the open sheet (screen pixels); entries scrolled out of the panel are outside its list area. */
/* The part of the open sheet that shows entries (screen pixels). */
void tm_sheet_list_rect(const tm_state *s, int *x, int *y, int *w, int *h);
void tm_sheet_entry_rect(const tm_state *s, int entry, int *x, int *y, int *w, int *h);
int tm_text_scale(float ppmm, float mm);
