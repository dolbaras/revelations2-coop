/* pgate.inc: the partner gate of the stage change, 0.3.4 (docs\world.md "Partner gate (0.3.4)"). Included from world.inc after scene.inc, before scen.inc (the stage
 * gate in scen.inc h_epi_update reports to pg_gate_report). Logic and its tests: pgate_logic.h / tests/test_pgate.c.
 *
 *   hold    the stage gate (scen.inc) holds the area change while another living human's floor does not belong to the new stage; each frame it holds it reports the human it waits
 *           for. The hold lasts pg_gate_limit() (default 90 s; 25 s with `net pgate 0`), then the 0.3.2 rule at the timeout (unchanged).
 *   strip   this PC waits for the partner -> "Waiting for <name> to reach the next area. Press G (L3+R3 on a pad) to call."; this PC's own human is the one left behind ->
 *           "<name> is waiting for you at the next area."
 *   call    key G (the free letter of the stock config; real or injected) or both stick clicks L3+R3 while this PC waits for the partner: one event (CP_EV_USER + 0x73),
 *           the partner's PC shows "<name> is calling you!" for 4.5 s.
 *   switch  `net pgate [0|1]` / REV2_PGATE=0, `net pgate wait <s>` / REV2_PGATE_WAIT=<s>, `net pgate call` (LAB: one press of the call), `net pgate status`.
 */
#include "pgate_logic.h"
#define PG_LOG "pgate: "

enum { EV_PG = 0x173 };   /* CP_EV_USER + 0x73 PGATE (docs\protocol.md): handled in every glue state (coop_game.inc handle_notes) */
enum { PGO_CALL = 1 };    /* u8 op, u8 target area & 0xFF (the area change the sender waits for) */

static int g_pg_on = 1, g_pg_seconds = PG_WAIT_DEFAULT_S, g_pg_wait_slot = -1, g_pg_target, g_pg_kind_seen, g_pg_lab_press;
static unsigned g_pg_report_t, g_pg_banner_t, g_pg_call_until;
static char g_pg_call_name[48];
static pg_call_t g_pg_call;
static unsigned g_pg_holds, g_pg_calls_tx, g_pg_calls_rx, g_pg_calls_dropped, g_pg_strips[3], g_pg_longest_ms, g_pg_lab_lost, g_pg_logs;

static unsigned pg_limit_ms(void) { return pg_gate_limit(g_pg_on, g_pg_seconds); }

/* scen.inc h_epi_update: the stage gate holds the area change for the human of `wait_slot` (target = the stage it would change to), `since` = when this hold began */
static void pg_gate_report(int wait_slot, int target, unsigned now, unsigned since)
{
    if (!g_pg_report_t) {
        g_pg_holds++;
        if (g_pg_logs < 40) g_pg_logs++, r2_log(PG_LOG "the stage gate holds the area change to %d for the human of slot %d (my slot %d), limit %u ms", target, wait_slot, g_my_slot, pg_limit_ms());
    }
    g_pg_wait_slot = wait_slot, g_pg_target = target;
    g_pg_report_t = now ? now : 1;
    if (now - since > g_pg_longest_ms) g_pg_longest_ms = now - since;
}

static void pgate_on_event(const cp_event *e)
{
    if (e->len < 1 || e->body[0] != PGO_CALL) return;
    unsigned show = pg_call_show(g_pg_on, g_cs && cs_active(g_cs));
    if (!show) {
        g_pg_calls_dropped++;
        return;
    }
    char name[48];
    sc_partner(name, sizeof name);
    snprintf(g_pg_call_name, sizeof g_pg_call_name, "%s", name[0] ? name : "...");
    g_pg_call_until = GetTickCount() + show;
    g_pg_calls_rx++;
    if (g_pg_logs < 40) g_pg_logs++, r2_log(PG_LOG "%s called me (their area change waits for me%s)", g_pg_call_name, e->len >= 2 ? "" : ", no area");
}

static void pgate_frame(void)
{
    if (!g_pg_on || !g_cs || !cs_active(g_cs)) return;
    unsigned now = GetTickCount();
    char name[48];
    int have = sc_partner(name, sizeof name);
    int holding = pg_fresh(now, g_pg_report_t);
    if (!holding) g_pg_report_t = 0;
    int kind = pg_kind(g_pg_on, holding, g_pg_wait_slot, g_my_slot, have);
    int down = menu_call_input();
    if (g_pg_lab_press > 0) down = 1, g_pg_lab_press--;
    if (pg_call_decide(&g_pg_call, down, kind, now)) {
        unsigned char b[2] = {PGO_CALL, (unsigned char)(g_pg_target & 0xFF)};
        if (cs_send_event(g_cs, EV_PG, b, 2) > 0) g_pg_calls_tx++;
        if (g_pg_logs < 40) g_pg_logs++, r2_log(PG_LOG "I called %s (my area change to %d waits for them)", name, g_pg_target);
        g_pg_banner_t = 0;   /* the strip is renewed at once */
    }
    if (kind != g_pg_kind_seen) {
        if (kind != PG_NONE) g_pg_strips[kind - 1]++;
        if (g_pg_logs < 40) g_pg_logs++, r2_log(PG_LOG "strip %s", kind == PG_WAIT_PARTNER ? "wait for the partner" : kind == PG_WAIT_ME ? "partner waits for me" : "off");
        g_pg_kind_seen = kind;
    }
    int calling = g_pg_call_until && (int)(g_pg_call_until - now) > 0;
    if (!calling) g_pg_call_until = 0;
    if ((calling || kind != PG_NONE) && (!g_pg_banner_t || now - g_pg_banner_t >= PG_STRIP_REFRESH_MS)) {
        g_pg_banner_t = now ? now : 1;
        if (calling) menu_banner(MB_GATE_CALL, g_pg_call_name, PG_STRIP_LIFE_MS);
        else menu_banner(kind == PG_WAIT_PARTNER ? MB_GATE_WAIT : MB_GATE_ME, name, PG_STRIP_LIFE_MS);
    } else if (!calling && kind == PG_NONE && g_pg_banner_t) {
        g_pg_banner_t = 0;
        menu_banner(MB_NONE, NULL, 0);
    }
}

static void pgate_command(const char *arg, char *out, int size)
{
    while (*arg == ' ') arg++;
    if (*arg == '0' || *arg == '1') g_pg_on = *arg == '1';
    else if (!strncmp(arg, "wait", 4)) {
        const char *v = arg + 4;
        while (*v == ' ') v++;
        if (*v) g_pg_seconds = atoi(v);
    } else if (!strncmp(arg, "call", 4)) {
        g_pg_lab_press = 3;
        if (g_pg_kind_seen != PG_WAIT_PARTNER) g_pg_lab_lost++;
    }
    snprintf(out, (size_t)size,
             "partner gate %s: hold limit %u ms (setting %d s); holding %s (kind %d, waits for slot %d, my slot %d, target %d); holds %u, longest %u ms; strips wait %u / me %u; calls sent %u, received %u, dropped %u (LAB presses without a hold %u); call key G / L3+R3; last call from '%s'",
             g_pg_on ? "ON" : "off", pg_limit_ms(), g_pg_seconds, g_pg_report_t ? "yes" : "no", g_pg_kind_seen, g_pg_wait_slot, g_my_slot, g_pg_target, g_pg_holds, g_pg_longest_ms,
             g_pg_strips[0], g_pg_strips[1], g_pg_calls_tx, g_pg_calls_rx, g_pg_calls_dropped, g_pg_lab_lost, g_pg_call_name);
}

static void pgate_install(void)
{
    char v[16];
    if (r2_env("REV2_PGATE", v, sizeof v) && v[0] == '0') g_pg_on = 0;
    if (r2_env("REV2_PGATE_WAIT", v, sizeof v) && atoi(v) > 0) g_pg_seconds = atoi(v);
    r2_log(PG_LOG "partner gate %s (REV2_PGATE / `net pgate 0|1`), hold limit %u ms (REV2_PGATE_WAIT / `net pgate wait <s>`), call key G or L3+R3", g_pg_on ? "on" : "OFF", pg_limit_ms());
}
