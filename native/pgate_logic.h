/*
 * pgate_logic.h: the partner gate of the stage change (0.3.4). Pure logic (no Windows calls); tests\test_pgate.c checks it.
 *
 * What the game does on its own: the story's area change is driven by the floor of slot 0; with an AI partner it holds the change while the AI is far (the partner is told to
 * come). With a human partner the mod's stage gate (scen.inc h_epi_update, since 0.2.0) already holds the change while another living human's floor is not a floor of the new
 * stage, for at most WL_GATE_MS (25 s), and then lets the change go ahead (the human left behind then falls out of the old stage and the engine ends the game for both).
 * 0.3.4 makes that hold something a player can see and use:
 *   - a strip on the PC that waits: "Waiting for <name> to reach the next area. Press G (L3+R3 on a pad) to call." (kind PG_WAIT_PARTNER: the human the area change waits for
 *     is the partner's), and on the PC whose own human is the one left behind: "<name> is waiting for you at the next area." (kind PG_WAIT_ME);
 *   - the CALL action (key G, or the two stick clicks L3+R3 on a pad): sends one small event; the partner's PC shows "<name> is calling you!" for a few seconds;
 *   - the hold lasts as long as the player's setting says (default 90 s, 10 s to 10 min), the same safety net as before after it (the 0.3.2 rule at the timeout is unchanged).
 * No distance rule of its own: "far" = the other human's floor does not belong to the stage the change goes to (the engine's own test, the one that kills the human left behind).
 * `net pgate 0` / REV2_PGATE=0 = exactly 0.3.3 (25 s hold, no strip, no call event).
 */
#ifndef R2_PGATE_LOGIC_H
#define R2_PGATE_LOGIC_H

#include <stddef.h>

enum { PG_NONE = 0, PG_WAIT_PARTNER = 1, PG_WAIT_ME = 2 };

#define PG_WAIT_DEFAULT_S 90          /* the hold of the stage gate with the partner gate on */
#define PG_WAIT_MIN_S 10
#define PG_WAIT_MAX_S 600
#define PG_OLD_WAIT_MS 25000u         /* WL_GATE_MS: the 0.3.3 hold, used when the partner gate is off */
#define PG_CALL_COOLDOWN_MS 3000u     /* two calls at least this far apart (a held key is one call) */
#define PG_CALL_SHOW_MS 4500u         /* how long a received call stays on the strip */
#define PG_STRIP_REFRESH_MS 400u      /* the strip is renewed this often while the hold lasts (its life is PG_STRIP_LIFE_MS) */
#define PG_STRIP_LIFE_MS 1300u
#define PG_STALE_MS 700u              /* a hold report older than this is over (the area update runs every frame while it holds) */
#define PG_CALL_VK 'G'
#define PG_PAD_CHORD 0x00C0u          /* XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB */

/* the setting in seconds -> milliseconds (a value outside 10..600 is clamped; 0 or less = the default) */
static inline unsigned pg_wait_ms(int seconds)
{
    if (seconds <= 0) seconds = PG_WAIT_DEFAULT_S;
    if (seconds < PG_WAIT_MIN_S) seconds = PG_WAIT_MIN_S;
    if (seconds > PG_WAIT_MAX_S) seconds = PG_WAIT_MAX_S;
    return (unsigned)seconds * 1000u;
}

/* the hold limit the stage gate uses: 25 s with the partner gate off */
static inline unsigned pg_gate_limit(int on, int seconds)
{
#ifdef PG_MODEL_033
    (void)on, (void)seconds;
    return PG_OLD_WAIT_MS;   /* the 0.3.3 rule: 25 s, whatever the setting says */
#else
    return on ? pg_wait_ms(seconds) : PG_OLD_WAIT_MS;
#endif
}

/* which strip: the stage gate holds the area change for the human of slot `wait_slot`; `my_slot` is this PC's human. `have_partner` = a connected partner in the session. */
static inline int pg_kind(int on, int holding, int wait_slot, int my_slot, int have_partner)
{
#ifdef PG_MODEL_033
    (void)on, (void)holding, (void)wait_slot, (void)my_slot, (void)have_partner;
    return PG_NONE;   /* 0.3.3: the hold was silent */
#endif
    if (!on || !holding || wait_slot < 0 || !have_partner) return PG_NONE;
    return wait_slot == my_slot ? PG_WAIT_ME : PG_WAIT_PARTNER;
}

/* the hold report of the area hook is fresh */
static inline int pg_fresh(unsigned now, unsigned reported)
{
    return reported != 0 && (int)(now - reported) >= 0 && now - reported < PG_STALE_MS;
}

/* the call input as one decision per frame. st = 0 / 1 (the input was down at the last frame), down = the input now, kind = the current strip kind, last = tick of the last
 * sent call (0 = none). Returns 1 when a call is to be sent now. The call is sent only while this PC waits for the partner (the PC that is waited for has nobody to call). */
typedef struct { int was_down; unsigned last_call; } pg_call_t;
static inline int pg_call_decide(pg_call_t *c, int down, int kind, unsigned now)
{
    int edge = down && !c->was_down;
    c->was_down = down;
#ifdef PG_MODEL_033
    (void)kind, (void)now;
    return 0;   /* 0.3.3: no call */
#endif
    if (!edge || kind != PG_WAIT_PARTNER) return 0;
    if (c->last_call && (int)(now - c->last_call) >= 0 && now - c->last_call < PG_CALL_COOLDOWN_MS) return 0;
    c->last_call = now ? now : 1;
    return 1;
}

/* the received call: shown unless the partner gate is off here or no session runs. Returns the milliseconds the strip stays (0 = ignore). */
static inline unsigned pg_call_show(int on, int session_ok)
{
    return on && session_ok ? PG_CALL_SHOW_MS : 0u;
}

#endif
