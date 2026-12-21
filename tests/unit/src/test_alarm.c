#include <zephyr/ztest.h>

#include "alarm.h"

#define THRESHOLD 30000   /* 30 C */
#define HYST      1000    /* 1 C */

ZTEST_SUITE(alarm, NULL, NULL, NULL, NULL, NULL);

ZTEST(alarm, test_starts_off)
{
struct alarm a;

alarm_init(&a, THRESHOLD, HYST);
zassert_false(a.active);
}

ZTEST(alarm, test_turns_on_at_threshold)
{
struct alarm a;

alarm_init(&a, THRESHOLD, HYST);
zassert_false(alarm_update(&a, THRESHOLD - 1));
zassert_false(a.active);
zassert_true(alarm_update(&a, THRESHOLD));      /* >= turns it on */
zassert_true(a.active);
}

ZTEST(alarm, test_stays_on_inside_hysteresis_band)
{
struct alarm a;

alarm_init(&a, THRESHOLD, HYST);
alarm_update(&a, THRESHOLD + 500);
zassert_false(alarm_update(&a, THRESHOLD - 500));        /* 29.5 C: still on */
zassert_false(alarm_update(&a, THRESHOLD - HYST));       /* exactly 29 C: still on */
zassert_true(a.active);
}

ZTEST(alarm, test_turns_off_below_band)
{
struct alarm a;

alarm_init(&a, THRESHOLD, HYST);
alarm_update(&a, THRESHOLD);
zassert_true(alarm_update(&a, THRESHOLD - HYST - 1));    /* below 29 C */
zassert_false(a.active);
}

ZTEST(alarm, test_no_chattering_near_threshold)
{
struct alarm a;
int changes = 0;
const int32_t values[] = {29900, 30100, 29900, 30100, 29900, 30100};

alarm_init(&a, THRESHOLD, HYST);
for (size_t i = 0; i < ARRAY_SIZE(values); i++) {
changes += alarm_update(&a, values[i]) ? 1 : 0;
}

zassert_equal(changes, 1, "alarm changed %d times, expected 1", changes);
zassert_true(a.active);
}

ZTEST(alarm, test_configure_keeps_state_and_clamps_hysteresis)
{
struct alarm a;

alarm_init(&a, THRESHOLD, HYST);
alarm_update(&a, THRESHOLD);
alarm_configure(&a, 25000, -5);

zassert_true(a.active, "configure must not change the state");
zassert_equal(a.on_threshold, 25000);
zassert_equal(a.hysteresis, 0, "negative hysteresis must clamp to 0");
}
