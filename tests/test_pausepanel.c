/* test_pausepanel.c (0.3.4): the rows of the pause menu's co-op settings page (native/pausepanel_logic.h): which rows apply to which mode, the downed rule's cycle,
 * the input cycle, host only edits, every text in all 12 languages. */
#include <stdio.h>
#include <string.h>

#include "../native/pausepanel_logic.h"

static int bad, n;
#define CHECK(c, ...) do { n++; if (!(c)) { bad++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int g_lang;
static const char *tx(void *u, int id) { (void)u; return lobby_own_text(id, g_lang); }

static int has(const pp_row *r, int n_, int action) { for (int i = 0; i < n_; i++) if (r[i].action == action) return 1; return 0; }
static const pp_row *find(const pp_row *r, int n_, int action) { for (int i = 0; i < n_; i++) if (r[i].action == action) return &r[i]; return NULL; }

int main(void)
{
    pp_row r[PP_MAX_ROWS];
    pp_facts f;
    /* the downed cycle: off -> 30 -> 60 -> 120 -> never -> off, the other flag bits kept */
    int fl = 0, seen[5] = {0};
    for (int i = 0; i < 6; i++) {
        int ix = pp_downed_index(fl);
        CHECK(ix == i % 5, "downed index %d after %d steps", ix, i);
        seen[ix] = 1;
        fl = pp_downed_next_flags(fl | CP_SESS_CONT) & ~CP_SESS_CONT;
    }
    for (int i = 0; i < 5; i++) CHECK(seen[i], "downed value %d reached", i);
    CHECK((pp_downed_next_flags(CP_SESS_CONT | 1) & CP_SESS_CONT) != 0, "the CONT bit survives the cycle");
    CHECK(pp_downed_index(1) == 2 && pp_downed_index(1 | (1 << 1)) == 1 && pp_downed_index(1 | (2 << 1)) == 3 && pp_downed_index(1 | (3 << 1)) == 4 && pp_downed_index(6) == 0, "index of the flag byte");

    for (g_lang = 0; g_lang < 12; g_lang++) {
        memset(&f, 0, sizeof f);
        f.mode = PPM_HOST, f.partner_here = 1, f.partner_ping = 42, f.flags = 1, f.input_pref = 2;
        snprintf(f.partner, sizeof f.partner, "Anna");
        snprintf(f.version, sizeof f.version, "Resident Evil Revelations 2 Co-op 0.3.6");
        int k = pp_build(&f, tx, NULL, r);
        CHECK(k == 6 && r[0].action == PPA_NONE && r[0].grey && strstr(r[0].text, "0.3.6") && r[1].grey && strstr(r[1].text, "Anna") && strstr(r[1].text, "42"), "host with a partner: %d rows, first '%s' (lang %d)", k, k ? r[0].text : "", g_lang);
        CHECK(has(r, k, PPA_DOWNED) && !find(r, k, PPA_DOWNED)->grey, "host edits the downed rule");
        CHECK(has(r, k, PPA_INPUT) && has(r, k, PPA_REMOVE) && has(r, k, PPA_BACK) && !has(r, k, PPA_LEAVE), "host rows");
        CHECK(strstr(find(r, k, PPA_DOWNED)->text, "60"), "60 s shown: '%s'", find(r, k, PPA_DOWNED)->text);
        for (int i = 0; i < k; i++) CHECK(r[i].text[0] && !strchr(r[i].text, '%'), "row %d has text without a stray percent: '%s'", i, r[i].text);
        f.partner_here = 0;
        k = pp_build(&f, tx, NULL, r);
        CHECK(k == 4 && !has(r, k, PPA_REMOVE) && r[1].action == PPA_DOWNED, "host alone: no partner row, no remove (%d rows)", k);
        f.mode = PPM_GUEST, f.partner_here = 1;
        k = pp_build(&f, tx, NULL, r);
        CHECK(has(r, k, PPA_DOWNED) && find(r, k, PPA_DOWNED)->grey && has(r, k, PPA_LEAVE) && !has(r, k, PPA_REMOVE), "guest: the rule is read only, Leave instead of Remove");
        f.mode = PPM_SPLIT, f.split_kb = 1, f.p2_on = 0;
        k = pp_build(&f, tx, NULL, r);
        CHECK(k == 5 && has(r, k, PPA_LAYOUT) && has(r, k, PPA_INPUT) && has(r, k, PPA_P2_ON) && !has(r, k, PPA_P2_OFF) && has(r, k, PPA_BACK) && !has(r, k, PPA_DOWNED), "split, player 2 off");
        f.p2_on = 1;
        k = pp_build(&f, tx, NULL, r);
        CHECK(k == 6 && has(r, k, PPA_P2_OFF) && !has(r, k, PPA_P2_ON), "split, player 2 on");
        f.layout = 0;
        k = pp_build(&f, tx, NULL, r);
        CHECK(strstr(find(r, k, PPA_LAYOUT)->text, tx(NULL, LT_PP_LAYOUT_TB)) && strstr(find(r, k, PPA_LAYOUT)->text, tx(NULL, LT_PP_LAYOUT)) && !find(r, k, PPA_LAYOUT)->grey, "split layout row shows top and bottom (lang %d): '%s'", g_lang, find(r, k, PPA_LAYOUT)->text);
        f.layout = 1;
        k = pp_build(&f, tx, NULL, r);
        CHECK(strstr(find(r, k, PPA_LAYOUT)->text, tx(NULL, LT_PP_LAYOUT_SBS)), "split layout row shows side by side (lang %d): '%s'", g_lang, find(r, k, PPA_LAYOUT)->text);
        CHECK(strcmp(tx(NULL, LT_PP_LAYOUT_TB), tx(NULL, LT_PP_LAYOUT_SBS)) != 0 || g_lang >= 10, "the two layout values differ (lang %d)", g_lang);
        f.layout = 0;
        f.mode = PPM_HOST;
        k = pp_build(&f, tx, NULL, r);
        CHECK(!has(r, k, PPA_LAYOUT), "no layout row in a network game (each PC shows one full-screen view)");
        f.mode = PPM_SPLIT;
        f.mode = PPM_NONE;
        CHECK(pp_build(&f, tx, NULL, r) == 0, "no mode: no rows");
    }
    memset(&f, 0, sizeof f);
    f.mode = PPM_HOST, f.input_pref = 2;
    CHECK(pp_input_next(&f) == 1, "auto -> keyboard + mouse");
    f.input_pref = 1; CHECK(pp_input_next(&f) == 0, "keyboard + mouse -> gamepad");
    f.input_pref = 0; CHECK(pp_input_next(&f) == 2, "gamepad -> auto");
    f.mode = PPM_SPLIT, f.split_kb = 0; CHECK(pp_input_next(&f) == 1, "split: gamepad -> keyboard player");
    f.split_kb = 1; CHECK(pp_input_next(&f) == 0, "split: keyboard player -> gamepads");
    memset(&f, 0, sizeof f);
    f.layout = 0; CHECK(pp_layout_next(&f) == 1, "layout: top and bottom -> side by side");
    f.layout = 1; CHECK(pp_layout_next(&f) == 0, "layout: side by side -> top and bottom");
    printf("%d checks, %d failed\n", n, bad);
    return bad != 0;
}
