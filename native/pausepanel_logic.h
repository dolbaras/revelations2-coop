/*
 * pausepanel_logic.h (0.3.4): the model of the co-op settings page of the PAUSE menu. Pure C, no game, no Windows: menu.c builds the stock
 * list page from the rows below (the game's own pause-menu font and layout: a recycled page of the common menu, see notes/pause-menu.md), tests/test_pausepanel.c checks it.
 *
 * Rows are shown only when they apply:
 *   every mode starts with a grey line: the mod's name and version (owner request 2026-11-24)
 *   network, host:  [partner name + ping, grey]  Downed / revive: <Off|30 s|60 s|120 s|No limit>   Controls: <Auto|Keyboard + mouse|Gamepad>   [Remove partner]   Back
 *   network, guest: [partner name + ping, grey]  Downed / revive: <host's value, grey>              Controls: <...>                            Leave   Back
 *   split (one PC): Player 1: <Keyboard + mouse|Gamepad>   [Player 2: <Gamepad|->, grey]   Split layout: <Top and bottom|Side by side>   Split Screen | End Split Screen   Back
 * Selecting a value row cycles it. "Remove partner", "Leave", "Split Screen" and "End Split Screen" are the pause menu's own rows (the glue hands the selection to
 * the stock handler, which asks the stock question). Only the host changes the downed rule.
 */
#ifndef PAUSEPANEL_LOGIC_H
#define PAUSEPANEL_LOGIC_H

#include <stdio.h>
#include <string.h>

#include "lobby.h"

enum { PPM_NONE = 0, PPM_HOST, PPM_GUEST, PPM_SPLIT };
enum { PPA_NONE = 0, PPA_DOWNED, PPA_INPUT, PPA_REMOVE, PPA_LEAVE, PPA_P2_ON, PPA_P2_OFF, PPA_BACK, PPA_LAYOUT };
enum { PP_MAX_ROWS = 8, PP_TEXT = 160 };

typedef struct {
    int mode;                /* PPM_* */
    char partner[48];        /* the partner's shown name (network) */
    int partner_here;        /* a partner is connected (network) */
    int partner_ping;        /* ms, -1 unknown */
    int flags;               /* the session's flags byte: bit 0 downed rule on, bits 1..2 bleed-out preset (0 60 s, 1 30 s, 2 120 s, 3 never) */
    int input_pref;          /* network: 0 gamepad, 1 keyboard + mouse, 2 auto */
    int split_kb;            /* split: 1 = player 1 plays with the keyboard + mouse (kbsplit.inc), 0 = gamepads only */
    int p2_on;               /* split: the second human is in */
    int layout;              /* split: the layout of the two views, 0 = the game's own (top and bottom), 1 = side by side (splitlay.inc) */
    char version[64];        /* "Resident Evil Revelations 2 Co-op 0.3.4": the first (grey) line of every mode; a name and a number, never translated */
} pp_facts;

typedef struct {
    int action;              /* PPA_*; PPA_NONE = an information row */
    int grey;                /* shown greyed, not selectable */
    char text[PP_TEXT];      /* the whole row: "label: value" */
} pp_row;

typedef const char *(*pp_text_fn)(void *user, int lobby_text_id);

/* downed rule as a 0..4 index: 0 off, 1 30 s, 2 60 s, 3 120 s, 4 no limit */
static inline int pp_downed_index(int flags)
{
    if (!(flags & CP_SESS_DOWNED)) return 0;
    switch ((flags >> 1) & 3) {
    case 1: return 1;
    case 0: return 2;
    case 2: return 3;
    default: return 4;
    }
}

/* the flags byte of the NEXT value of the cycle (the CONT bit and anything above bit 2 are kept as they are) */
static inline int pp_downed_next_flags(int flags)
{
    static const int idx_flags[5] = {0, 1 | (1 << 1), 1 | (0 << 1), 1 | (2 << 1), 1 | (3 << 1)};
    int next = (pp_downed_index(flags) + 1) % 5;
    return (flags & ~7) | idx_flags[next];
}

static inline const char *pp_downed_text(int flags, pp_text_fn tx, void *u, char *out, size_t size)
{
    static const char *const secs[5] = {"", "30", "60", "120", ""};
    int i = pp_downed_index(flags);
    if (i == 0) snprintf(out, size, "%s", tx(u, LT_PP_OFF));
    else if (i == 4) snprintf(out, size, "%s", tx(u, LT_PP_NOLIMIT));
    else lobby_format(tx(u, LT_PP_SECS), secs[i], NULL, out, size);
    return out;
}

static inline const char *pp_input_text(const pp_facts *f, pp_text_fn tx, void *u)
{
    if (f->mode == PPM_SPLIT) return tx(u, f->split_kb ? LT_PP_KBM : LT_PP_PAD);
    return tx(u, f->input_pref == 1 ? LT_PP_KBM : f->input_pref == 0 ? LT_PP_PAD : LT_PP_AUTO);
}

static inline void pp_put(pp_row *r, int *n, int action, int grey, const char *label, const char *value)
{
    if (*n >= PP_MAX_ROWS) return;
    pp_row *w = &r[(*n)++];
    w->action = action, w->grey = grey;
    if (value && value[0]) snprintf(w->text, sizeof w->text, "%s: %s", label, value);
    else snprintf(w->text, sizeof w->text, "%s", label);
}

/* the rows for these facts; returns their number (0 = the pause row is not offered: no network game and no split screen) */
static inline int pp_build(const pp_facts *f, pp_text_fn tx, void *u, pp_row *rows)
{
    int n = 0;
    char v[PP_TEXT], nm[PP_TEXT];
    if (f->mode != PPM_NONE && f->version[0]) pp_put(rows, &n, PPA_NONE, 1, f->version, NULL);
    if (f->mode == PPM_HOST || f->mode == PPM_GUEST) {
        if (f->partner_here) {
            char ms[48];
            if (f->partner_ping >= 0) {
                char p[16];
                snprintf(p, sizeof p, "%d", f->partner_ping);
                lobby_format(tx(u, LT_MS), p, NULL, ms, sizeof ms);
                snprintf(nm, sizeof nm, "%s  (%s)", f->partner, ms);
            } else
                snprintf(nm, sizeof nm, "%s", f->partner);
            pp_put(rows, &n, PPA_NONE, 1, nm, NULL);
        }
        pp_put(rows, &n, PPA_DOWNED, f->mode == PPM_GUEST, tx(u, LT_DOWNED), pp_downed_text(f->flags, tx, u, v, sizeof v));
        pp_put(rows, &n, PPA_INPUT, 0, tx(u, LT_PP_CONTROLS), pp_input_text(f, tx, u));
        if (f->mode == PPM_HOST && f->partner_here) pp_put(rows, &n, PPA_REMOVE, 0, tx(u, LT_KICK), NULL);
        if (f->mode == PPM_GUEST) pp_put(rows, &n, PPA_LEAVE, 0, tx(u, LT_LEAVE), NULL);
        pp_put(rows, &n, PPA_BACK, 0, tx(u, LT_BACK), NULL);
    } else if (f->mode == PPM_SPLIT) {
        char p1[64], p2[64];
        snprintf(p1, sizeof p1, "%s 1", tx(u, LT_PLAYER));
        snprintf(p2, sizeof p2, "%s 2", tx(u, LT_PLAYER));
        pp_put(rows, &n, PPA_INPUT, 0, p1, pp_input_text(f, tx, u));
        if (f->p2_on) pp_put(rows, &n, PPA_NONE, 1, p2, tx(u, LT_PP_PAD));
        pp_put(rows, &n, PPA_LAYOUT, 0, tx(u, LT_PP_LAYOUT), tx(u, f->layout == 1 ? LT_PP_LAYOUT_SBS : LT_PP_LAYOUT_TB));
        pp_put(rows, &n, f->p2_on ? PPA_P2_OFF : PPA_P2_ON, 0, tx(u, f->p2_on ? LT_PP_SPLIT_END : LT_PP_SPLIT), NULL);
        pp_put(rows, &n, PPA_BACK, 0, tx(u, LT_BACK), NULL);
    }
    return n;
}

/* the next layout: top and bottom <-> side by side */
static inline int pp_layout_next(const pp_facts *f) { return f->layout == 1 ? 0 : 1; }

/* the next input value: network 2 auto -> 1 keyboard + mouse -> 0 gamepad -> 2; split toggles the keyboard player */
static inline int pp_input_next(const pp_facts *f)
{
    if (f->mode == PPM_SPLIT) return !f->split_kb;
    return f->input_pref == 2 ? 1 : f->input_pref == 1 ? 0 : 2;
}

#endif
