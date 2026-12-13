/* raise2_logic.h: the pure part of the cabinet hand-over (0.3.7, public issue #4 item 5), so tests/test_raise2.c can replay it without a game.
 *
 * The two-player cabinet of Episode 1 (uSm1872 = uSmRaise, layout (100,161,107)) runs in two phases (notes\release-037-prep.md, static analysis 2026-12-11):
 *   phase 1  one human presses the stock prompt: the sm picks the roles by character (Claire = the leader who raises, Moira = the one who squats through), the action chain 0 -> 1 -> 3 runs on
 *            both PCs (the co-op press replay of door.inc carries the press);
 *   phase 2  the sm's action state machine (0x7FE0E0) reaches state 4 and waits for the SECOND prompt (FUN_007FD690 creates it: on-use FUN_007FD550(sm, playerNo), can-use FUN_007FD5F0): the
 *            partner who squatted through (Moira) goes to the far side and presses it. FUN_007FD550 sets sm+0x4230[player], sm+0x37B8 bit 2 (the roles swap) and starts the RAISE event
 *            on that player; its update raises sm+0x1A61, state 4 passes and the RAISE2THROUGH event starts on the other player.
 * The second press is made by ONE human on ONE PC: the sm's action id does not change (3 all the time), so the set model scan of door.inc never sees it, and the other PC (where that human is
 * a puppet nobody presses for) waited in state 4 for ever: its leader stayed in the pulling pose. The fix sends the press (EV_W_RAISE2) and replays FUN_007FD550 for the presser's puppet
 * on the other PC once that PC's own chain is in state 4.
 *
 * -DR2R_MODEL_BEFORE_037 = the behaviour of 0.3.6 (nothing is sent): tests/build.sh checks that test_raise2 fails with it. */
#ifndef RAISE2_LOGIC_H
#define RAISE2_LOGIC_H

enum r2r_plan { R2R_DROP = 0, R2R_WAIT, R2R_APPLY };

#define R2R_ACT_RAISE 3       /* cSmRaiseCoopAct_Raise: the sm's action while both phases run */
#define R2R_STATE_WAIT 4      /* the action's state machine (+0x14) waits for the second press (flag sm+0x1A61) */
#define R2R_MAX_WAIT_MS 10000u

/* sender: the stock callback FUN_007FD550(sm, slot) ran. replay = this PC is replaying the partner's press (g_w_replay), mode_before / mode_after = sm+0x37B8 bit 2 around the call
 * (the press took effect: 0 -> 1) */
static int r2r_send(int replay, int slot, int my_slot, int mode_before, int mode_after)
{
#ifdef R2R_MODEL_BEFORE_037
    (void)replay, (void)slot, (void)my_slot, (void)mode_before, (void)mode_after;
    return 0;
#else
    return replay == 0 && slot >= 0 && slot < 2 && slot == my_slot && mode_before == 0 && mode_after == 1;
#endif
}

/* receiver: what to do with a press that arrived age_ms ago. act = the local sm's action id, st = its action's state (+0x14), mode = local sm+0x37B8 bit 2, pressed = sm+0x4230[slot] */
static int r2r_plan(int act, int st, int mode, int pressed, unsigned age_ms)
{
    if (mode || pressed) return R2R_DROP;                  /* this PC's chain already took the second press (its own, or an earlier replay) */
    if (act == R2R_ACT_RAISE && st == R2R_STATE_WAIT) return R2R_APPLY;
    if (age_ms > R2R_MAX_WAIT_MS) return R2R_DROP;         /* this PC never got to the second prompt */
    return R2R_WAIT;                                       /* its own first phase is still running (the two PCs are a few frames apart) */
}

#endif
