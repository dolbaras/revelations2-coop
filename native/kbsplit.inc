/* kbsplit.inc: keyboard + mouse for player 1 and ONE gamepad for player 2 in the game's OWN split screen (0.3.4; OFF by default: `net splitkb 1` / REV2_SPLITKB=1).
 * Included from world.inc after scen.inc. Why it does not work in the stock game (notes\pgate-034.md): the story block's input word +0x15C4BC (1 = keyboard + mouse) is cleared by
 * FUN_009885D0 while the coop flag is on (split screen = pads only); the player's input update cPadEx_vf5 (0xA152D0, thiscall, arg = the player) reads the keyboard / mouse for EVERY
 * type-0 player while the word is 1; and one real pad would always become pad slot 0 = player 1.
 * Four parts, all only while no co-op session runs (the network game has its own rules, coop_game.inc kbm_patch / input_pass):
 *   1. kbm_patch(1): the 6-byte JZ at 0x98861C is NOPed, so the word is not cleared in split screen;
 *   2. testmode_pad_keep(0/1) + testmode_pad_human(1): game user 0 is a neutral "connected" pad (the keyboard player's pad slot), the real pad becomes game user 1 = pad slot 1 = the pad
 *      whose Start press joins player 2 (Coop_PollStartOnOtherPad; the same mapping the Rev1 mod uses, notes of its kbpad branch);
 *   3. h_padex: the word is forced to 1 for player 1 and shown as 0 to the player whose seat is 1 (player 2) for the duration of that one call, so player 2 reads its pad;
 *   4. input_pass (coop_game.inc) stays out of it (g_ks_applied): the keyboard is player 1's device whatever the pad does.
 * `net splitkb [0|1]` status line: applied, hook, calls, player-2 calls (word hidden), keyboard calls. */
typedef void(__attribute__((thiscall)) *padex_t)(unsigned self, unsigned player);
static padex_t o_padex;
static int g_ks_on, g_ks_env_done;
static unsigned g_ks_calls, g_ks_p2, g_ks_p1, g_ks_logs;
int coop_splitkb_on(void) { return g_ks_on; }   /* 0.3.4: the pause menu's co-op page (menu.c) */

static __attribute__((thiscall)) void h_padex(unsigned self, unsigned player)
{
    unsigned sb = 0;
    int hid = 0;
    if (g_ks_applied && player && (sb = story_block()) != 0 && rd32(player + 0x7920) == 0) {
        unsigned one = 1, zero = 0;
        g_ks_calls++;
        if (rd32(player + 0x7924) == 1) {   /* the seat of player 2 (sBioPad_GetPad2State): its pad, not the keyboard */
            wr(sb + 0x15C4BC, &zero, 4);
            hid = 1, g_ks_p2++;
        } else {
            if (rd32(sb + 0x15C4BC) != 1) wr(sb + 0x15C4BC, &one, 4);
            g_ks_p1++;
        }
    }
    o_padex(self, player);
    if (hid) {
        unsigned one = 1;
        wr(sb + 0x15C4BC, &one, 4);
    }
}

static int ks_install(void)
{
    static const unsigned char b_padex[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0};   /* push ebp; mov ebp, esp; and esp, -16 */
    if (o_padex) return 1;
    void *t = w_tramp(0xA152D0, b_padex, 6);
    if (!t) return 0;
    o_padex = (padex_t)t;
    w_jmp(0xA152D0, 6, (void *)h_padex);
    r2_log("splitkb: hook on the player input update 0xA152D0 installed");
    return 1;
}

/* per frame (coop_game_frame), session or not */
static void ks_frame(void)
{
    if (!g_ks_env_done) {
        char v[8];
        g_ks_env_done = 1;
        if (r2_env("REV2_SPLITKB", v, sizeof v) ? v[0] == '1' : menu_split_keyboard()) g_ks_on = 1;   /* env first (REV2_SPLITKB=0 beats the ini), else rev2_coop.ini split_keyboard=1 */
    }
    int want = g_ks_on && !(g_cs && cs_active(g_cs));
    if (want == g_ks_applied) return;
    if (want) {
        if (!ks_install() || !kbm_patch(1)) {
            g_ks_on = 0;
            r2_log("splitkb: cannot be applied (hook or keyboard patch failed): off");
            return;
        }
        testmode_pad_keep(0, 1), testmode_pad_keep(1, 1), testmode_pad_human(1);
        g_ks_applied = 1;
        r2_log("splitkb: ON (keyboard + mouse = player 1, the real pad = game user 1 = player 2)");
    } else {
        g_ks_applied = 0;
        if (g_cs && cs_active(g_cs)) {   /* a session started: its glue owns the keyboard patch and the pad mapping from here on */
            r2_log("splitkb: off (a co-op session runs; the session's own input rules apply)");
            return;
        }
        testmode_pad_keep(0, 0), testmode_pad_keep(1, 0), testmode_pad_human(-1);
        kbm_patch(0);
        r2_log("splitkb: off (switched off)");
    }
}

static void ks_command(const char *arg, char *out, int size)
{
    while (*arg == ' ') arg++;
    if (*arg == '0' || *arg == '1') g_ks_on = *arg == '1';
    snprintf(out, (size_t)size, "splitkb %s (applied %d, hook %s): input calls %u, player 1 (keyboard) %u, player 2 (pad, word hidden) %u; mode word %d",
             g_ks_on ? "ON" : "off", g_ks_applied, o_padex ? "installed" : "no", g_ks_calls, g_ks_p1, g_ks_p2, story_block() ? (int)rd32(story_block() + 0x15C4BC) : -1);
}
