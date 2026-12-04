/* pitch.inc: the partner's aim PITCH on the puppet (0.3.5). Included from world.inc before the hooks are installed (needs w_jmp from world.inc, rd32 / wr / r2_log from coop3.c).
 *
 * Why: the puppet of a partner holds the weapon LEVEL whatever the partner does with the stick or the mouse. Cause (lab 2026-12-04, notes\release-035-prep.md "Item 2"): the engine keeps the
 * aim pitch in player +0x798C (a duplicate in +0x7990; about -0.96 looking up, +0.98 level) and in the player's aim camera object (+0x828 / +0x838). The player's aim pose function
 * (FUN_007153A0, thiscall, 7 stack arguments, called from the motion controller 0x724FA3 for every player) computes that value (xmm1, clamped) from the aim target and stores it at 0x718617..0x71862F;
 * on a puppet the target is this PC's, so the value stays level (0.021) and every write from outside (the frame hook, the console) is overwritten within the frame.
 * What: the sender puts its +0x798C into STATE (`aimp`, coop_proto.h cp_aimp_enc); the receiver (apply_remote -> pit_set_remote) remembers it; a small stub at 0x718610 (the `mov eax, [esp+0x150]` before
 * the stores, 7 bytes checked) passes the computed value through h_pit_fix, which returns the partner's value for the PUPPET'S aim pose call only and only while the value is fresh (<= 400 ms),
 * so the camera object, +0x798C / +0x7990 and everything that follows in the frame (the pose, the shot vector FUN_006EF600) read the partner's pitch. A sender of 0.3.4 sends no value (0): nothing changes.
 * Switch: `net pitch [0|1]`, REV2_AIMPITCH=0. Counters in `net pitch`.
 */
#define PIT_LOG "pitch: "
#define PIT_SITE 0x718610u
#define PIT_BACK 0x718617u
#define PIT_FRESH_MS 400u

static int g_pit_on = 1, g_pit_installed, g_pit_logged;
static unsigned g_pit_obj, g_pit_t, g_pit_applied, g_pit_calls, g_pit_other, g_pit_bits;   /* g_pit_bits = the float's bits: the stub works with integers only */
static float g_pit_val;

static void pit_set_remote(unsigned puppet, int16_t aimp)
{
    float v;
    if (!g_pit_on || !puppet || !cp_aimp_dec(aimp, &v)) {
        g_pit_obj = 0;
        return;
    }
    g_pit_val = v, g_pit_obj = puppet, g_pit_t = GetTickCount();
    memcpy(&g_pit_bits, &v, 4);
    if (g_pit_applied && !g_pit_logged) g_pit_logged = 1, r2_log(PIT_LOG "the puppet's aim pitch now follows its owner (value %.3f, %u calls of the pose function replaced)", v, g_pit_applied);
}

/* cdecl: the value the aim pose function computed (float bits) and its player (esi); returns the float bits to store. Runs in the middle of the engine's function: integer work only (no
 * logging, no floating point: the xmm registers of the function are live around it). */
static unsigned __attribute__((cdecl)) h_pit_fix(unsigned xbits, unsigned player)
{
    g_pit_calls++;
    if (!g_pit_obj || player != g_pit_obj || GetTickCount() - g_pit_t > PIT_FRESH_MS) {
        g_pit_other++;
        return xbits;
    }
    g_pit_applied++;
    return g_pit_bits;
}

static void pit_install(void)
{
    char v[8];
    static const unsigned char b_site[] = {0x8B, 0x84, 0x24, 0x50, 0x01, 0x00, 0x00};   /* mov eax, [esp+0x150] (FUN_007153A0, before the stores of the pitch) */
    unsigned char cur[7];
    if (r2_env("REV2_AIMPITCH", v, sizeof v) && v[0] == '0') g_pit_on = 0;
    if (!r2_safe_read((void *)PIT_SITE, cur, 7) || memcmp(cur, b_site, 7) != 0) {
        r2_log(PIT_LOG "bytes at %08x are not the expected ones: NOT installed", PIT_SITE);
        return;
    }
    unsigned char *t = VirtualAlloc(NULL, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!t) return;
    unsigned char *q = t;
    *q++ = 0x66, *q++ = 0x0F, *q++ = 0x7E, *q++ = 0xC8;                     /* movd eax, xmm1 */
    *q++ = 0x56;                                                             /* push esi (the player) */
    *q++ = 0x50;                                                             /* push eax (the value) */
    *q++ = 0xB8, *(unsigned *)q = (unsigned)h_pit_fix, q += 4;               /* mov eax, h_pit_fix */
    *q++ = 0xFF, *q++ = 0xD0;                                                /* call eax */
    *q++ = 0x83, *q++ = 0xC4, *q++ = 0x08;                                   /* add esp, 8 */
    *q++ = 0x66, *q++ = 0x0F, *q++ = 0x6E, *q++ = 0xC8;                     /* movd xmm1, eax */
    memcpy(q, b_site, 7), q += 7;                                            /* the instruction the jump replaced */
    *q++ = 0xE9, *(int *)q = (int)(PIT_BACK - (unsigned)(q + 4)), q += 4;    /* jmp back */
    FlushInstructionCache(GetCurrentProcess(), t, 64);
    g_pit_installed = w_jmp(PIT_SITE, 7, t);
    r2_log(PIT_LOG "aim pose pitch stub at %08x: %s (switch %s)", PIT_SITE, g_pit_installed ? "installed" : "NOT installed", g_pit_on ? "on" : "off");
}

static void pit_command(const char *rest, char *out, size_t size)
{
    if (rest && rest[0]) g_pit_on = atoi(rest) != 0;
    snprintf(out, size, "pitch: %s, stub %s; pose calls %u, replaced on the puppet %u, other players / stale %u; last value %.3f (%s)", g_pit_on ? "on" : "off", g_pit_installed ? "installed" : "NOT installed",
             g_pit_calls, g_pit_applied, g_pit_other, g_pit_val, g_pit_obj ? "fresh from the partner" : "none");
}
