/* raise2.inc: the cabinet hand-over (0.3.7, public issue #4 item 5). Included from world.inc after door.inc; the pure rules are in raise2_logic.h (design and static analysis there and in
 * notes\release-037-prep.md). The stock on-use callback of the cabinet's second prompt is FUN_007FD550(sm, playerNo) (cdecl, void). It is detoured: when this PC's human presses it the press is
 * sent (EV_W_RAISE2: layout a (i32), b, c (u16), slot (u8)); the other PC replays the callback for the presser's puppet when its own chain waits in state 4.
 * Switch: `net w doors raise2 0|1`, REV2_RAISE2=0. Counters in the `net w doors` status line. */
#include "raise2_logic.h"
#define R2R_LOG "raise2: "
static unsigned w_find_active(unsigned cell, int a, unsigned b, unsigned c);
#define R2R_SITE 0x7FD550u
#define SSETMODEL_CELL 0x1581920u   /* same as door.inc (included after this file) */

typedef void(__attribute__((cdecl)) *raise2_use_t)(unsigned sm, unsigned slot);
static raise2_use_t o_raise2_use;
static int g_r2r_on = 1, g_r2r_installed;
static unsigned g_r2r_tx, g_r2r_rx, g_r2r_applied, g_r2r_dropped, g_r2r_waited;
static struct { int valid, a; unsigned b, c, slot, t0; } g_r2r_pend;

static void __attribute__((cdecl)) h_raise2_use(unsigned sm, unsigned slot)
{
    int before = sm ? (int)((rd32(sm + 0x37B8) >> 2) & 1) : 0;
    o_raise2_use(sm, slot);
    if (!g_r2r_on || !sm) return;
    int after = (int)((rd32(sm + 0x37B8) >> 2) & 1);
    if (!r2r_send(g_w_replay, (int)slot, g_my_slot, before, after)) return;
    if (!w_session_running()) return;
    layout_t l;
    if (!layout_of(sm, &l)) return;
    unsigned char b[9];
    memcpy(b, &l.a, 4), memcpy(b + 4, &l.b, 2), memcpy(b + 6, &l.c, 2), b[8] = (unsigned char)slot;
    w_ev_send(EV_W_RAISE2, b, 9);
    g_r2r_tx++;
    r2_log(R2R_LOG "my second press on the cabinet (%d,%u,%u) (slot %u) sent", l.a, l.b, l.c, slot);
}

static void raise2_event(const cp_event *e)
{
    if (e->len < 9 || !g_r2r_on) return;
    g_r2r_rx++;
    memcpy(&g_r2r_pend.a, e->body, 4);
    g_r2r_pend.b = e->body[4] | (e->body[5] << 8), g_r2r_pend.c = e->body[6] | (e->body[7] << 8), g_r2r_pend.slot = e->body[8];
    g_r2r_pend.t0 = GetTickCount() ? GetTickCount() : 1, g_r2r_pend.valid = 1;
}

static void raise2_tick(void)
{
    if (!g_r2r_pend.valid) return;
    unsigned now = GetTickCount(), age = now - g_r2r_pend.t0;
    unsigned sm = w_find_active(SSETMODEL_CELL, g_r2r_pend.a, g_r2r_pend.b, g_r2r_pend.c), presser = g_r2r_pend.slot < 2 ? player_obj((int)g_r2r_pend.slot) : 0;
    int plan = R2R_DROP;
    if (sm && presser && presser != player_obj(g_my_slot) && o_raise2_use) {
        unsigned act = rd32(sm + 0x1A68);
        int st = act ? (int)rd32(act + 0x14) : -1;
        plan = r2r_plan((int)rd32(sm + 0x1A54), st, (int)((rd32(sm + 0x37B8) >> 2) & 1), g_r2r_pend.slot < 8 ? (int)(rd32(sm + 0x4230 + (g_r2r_pend.slot & ~3u)) >> (8 * (g_r2r_pend.slot & 3u)) & 0xFF) : 0, age);
    } else if (age <= R2R_MAX_WAIT_MS) plan = R2R_WAIT;
    if (plan == R2R_WAIT) {
        g_r2r_waited++;
        return;
    }
    g_r2r_pend.valid = 0;
    if (plan == R2R_DROP) {
        g_r2r_dropped++;
        r2_log(R2R_LOG "the partner's second press on (%d,%u,%u) not replayed (already taken here, or this PC never reached the prompt in %u ms)", g_r2r_pend.a, g_r2r_pend.b, g_r2r_pend.c, age);
        return;
    }
    g_w_replay++;
    o_raise2_use(sm, g_r2r_pend.slot);
    g_w_replay--;
    g_r2r_applied++;
    r2_log(R2R_LOG "the partner's second press replayed on (%d,%u,%u) for slot %u after %u ms: sm +37B8 %08x, action state %d", g_r2r_pend.a, g_r2r_pend.b, g_r2r_pend.c, g_r2r_pend.slot, age, rd32(sm + 0x37B8),
           (int)rd32(rd32(sm + 0x1A68) + 0x14));
}

static void raise2_install(int *ok)
{
    char v[8];
    static const unsigned char b_site[] = {0x56, 0x8B, 0x74, 0x24, 0x08};   /* push esi; mov esi, [esp+8] */
    void *t;
    if (r2_env("REV2_RAISE2", v, sizeof v) && v[0] == '0') g_r2r_on = 0;
    if (g_r2r_installed) return;
    if ((t = w_tramp(R2R_SITE, b_site, 5))) {
        o_raise2_use = (raise2_use_t)t;
        *ok += w_jmp(R2R_SITE, 5, (void *)h_raise2_use);
        g_r2r_installed = 1;
    }
}
