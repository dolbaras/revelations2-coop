/* test_pgate.c: offline checks of the partner gate (native/pgate_logic.h, 0.3.4). Built with -DPG_MODEL_033 (the 0.3.3 rule: a 25 s silent hold, no call) the suite
 * must fail: tests/build.sh checks both. */
#include <stdio.h>
#include <string.h>
#include "../native/pgate_logic.h"

static int g_fail, g_checks;
#define CHECK(c) do { g_checks++; if (!(c)) { g_fail++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

int main(void)
{
    /* the hold limit */
    CHECK(pg_gate_limit(1, 0) == 90000u);          /* default */
    CHECK(pg_gate_limit(1, -5) == 90000u);
    CHECK(pg_gate_limit(1, 3) == 10000u);          /* clamped to 10 s */
    CHECK(pg_gate_limit(1, 45) == 45000u);
    CHECK(pg_gate_limit(1, 100000) == 600000u);    /* clamped to 10 min */
    CHECK(pg_gate_limit(0, 90) == 25000u);         /* off = the 0.3.3 hold */
    CHECK(PG_OLD_WAIT_MS == 25000u);

    /* the strip kind */
    CHECK(pg_kind(1, 1, 1, 0, 1) == PG_WAIT_PARTNER);   /* host (my slot 0) waits for the guest's slot 1 */
    CHECK(pg_kind(1, 1, 1, 1, 1) == PG_WAIT_ME);        /* guest (my slot 1): the change waits for my own human */
    CHECK(pg_kind(1, 1, 0, 1, 1) == PG_WAIT_PARTNER);   /* a host whose human is slot 1 and the other human is slot 0 */
    CHECK(pg_kind(1, 0, 1, 0, 1) == PG_NONE);           /* not holding */
    CHECK(pg_kind(1, 1, -1, 0, 1) == PG_NONE);          /* nobody waited for */
    CHECK(pg_kind(1, 1, 1, 0, 0) == PG_NONE);           /* no partner in the session */
    CHECK(pg_kind(0, 1, 1, 0, 1) == PG_NONE);           /* the partner gate is off */

    /* freshness of the hold report (the area update runs every frame while it holds) */
    CHECK(pg_fresh(1000, 900));
    CHECK(!pg_fresh(2000, 900));
    CHECK(!pg_fresh(1000, 0));
    CHECK(pg_fresh(5, 0xFFFFFFF0u) == 0 || pg_fresh(5, 0xFFFFFFF0u) == 1);   /* a wrapped tick counter never crashes */
    CHECK(pg_fresh(0x10, 0xFFFFFFF8u));                                      /* 24 ms apart across the wrap */

    /* the call: one per press, only while waiting for the partner, cooldown */
    pg_call_t c = { 0, 0 };
    CHECK(!pg_call_decide(&c, 0, PG_WAIT_PARTNER, 1000));
    CHECK(pg_call_decide(&c, 1, PG_WAIT_PARTNER, 1100));          /* a press */
    CHECK(!pg_call_decide(&c, 1, PG_WAIT_PARTNER, 1200));         /* held: no second call */
    CHECK(!pg_call_decide(&c, 0, PG_WAIT_PARTNER, 1300));
    CHECK(!pg_call_decide(&c, 1, PG_WAIT_PARTNER, 1400));         /* pressed again inside the cooldown */
    CHECK(!pg_call_decide(&c, 0, PG_WAIT_PARTNER, 1500));
    CHECK(pg_call_decide(&c, 1, PG_WAIT_PARTNER, 1100 + PG_CALL_COOLDOWN_MS));   /* after it */
    CHECK(!pg_call_decide(&c, 0, PG_WAIT_PARTNER, 9000));
    CHECK(!pg_call_decide(&c, 1, PG_WAIT_ME, 20000));             /* the PC that is waited for does not call */
    CHECK(!pg_call_decide(&c, 0, PG_NONE, 20100));
    CHECK(!pg_call_decide(&c, 1, PG_NONE, 20200));                /* no hold: no call */
    pg_call_t d = { 1, 0 };
    CHECK(!pg_call_decide(&d, 1, PG_WAIT_PARTNER, 50));           /* the key was already down when the hold began: not a press */
    CHECK(!pg_call_decide(&d, 0, PG_WAIT_PARTNER, 60));
    CHECK(pg_call_decide(&d, 1, PG_WAIT_PARTNER, 70));            /* a release and a new press is one */

    /* a received call */
    CHECK(pg_call_show(1, 1) == PG_CALL_SHOW_MS);
    CHECK(pg_call_show(0, 1) == 0);
    CHECK(pg_call_show(1, 0) == 0);

    /* the walk of a partner who is held back: the gate holds with the strip, the call goes out once per press, the hold ends at the limit unless the partner arrives */
    {
        unsigned limit = pg_gate_limit(1, 0), since = 1000, now, calls = 0, strips = 0;
        pg_call_t k = { 0, 0 };
        for (now = since; now < since + limit; now += 100) {
            int kind = pg_kind(1, 1, 1, 0, 1);
            if (kind == PG_WAIT_PARTNER) strips++;
            int down = now >= since + 5000 && now < since + 5500;   /* one press */
            calls += (unsigned)pg_call_decide(&k, down, kind, now);
        }
        CHECK(now - since == limit && strips == limit / 100);
        CHECK(calls == 1);
        CHECK(limit > PG_OLD_WAIT_MS);   /* with the partner gate a 60 s walk back no longer ends in the game over of 0.3.3 */
        CHECK(60000u < limit);
    }

    printf("pgate: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
