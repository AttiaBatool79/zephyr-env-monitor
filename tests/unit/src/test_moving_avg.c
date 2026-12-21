#include <errno.h>
#include <zephyr/ztest.h>

#include "moving_avg.h"

ZTEST_SUITE(moving_avg, NULL, NULL, NULL, NULL, NULL);

ZTEST(moving_avg, test_init_rejects_bad_window)
{
struct moving_avg f;

zassert_equal(moving_avg_init(&f, 0), -EINVAL);
zassert_equal(moving_avg_init(&f, MOVING_AVG_MAX_WINDOW + 1), -EINVAL);
zassert_equal(moving_avg_init(NULL, 4), -EINVAL);
zassert_ok(moving_avg_init(&f, MOVING_AVG_MAX_WINDOW));
}

ZTEST(moving_avg, test_partial_window_averages_seen_samples)
{
struct moving_avg f;

zassert_ok(moving_avg_init(&f, 4));
zassert_equal(moving_avg_update(&f, 10), 10);
zassert_equal(moving_avg_update(&f, 20), 15);
zassert_equal(moving_avg_update(&f, 30), 20);
}

ZTEST(moving_avg, test_full_window_drops_oldest)
{
struct moving_avg f;

zassert_ok(moving_avg_init(&f, 3));
moving_avg_update(&f, 10);
moving_avg_update(&f, 20);
zassert_equal(moving_avg_update(&f, 30), 20);   /* (10+20+30)/3 */
zassert_equal(moving_avg_update(&f, 40), 30);   /* (20+30+40)/3 */
zassert_equal(moving_avg_update(&f, 100), 56);  /* (30+40+100)/3 */
}

ZTEST(moving_avg, test_negative_values)
{
struct moving_avg f;

zassert_ok(moving_avg_init(&f, 2));
zassert_equal(moving_avg_update(&f, -1000), -1000);
zassert_equal(moving_avg_update(&f, -3000), -2000);
}

ZTEST(moving_avg, test_constant_input_stays_constant)
{
struct moving_avg f;

zassert_ok(moving_avg_init(&f, 8));
for (int i = 0; i < 20; i++) {
zassert_equal(moving_avg_update(&f, 25000), 25000);
}
}
