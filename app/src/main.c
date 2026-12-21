#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "moving_avg.h"
#include "sim_sensor.h"

LOG_MODULE_REGISTER(env_monitor, LOG_LEVEL_INF);

#define SAMPLE_PERIOD_MS 1000
#define FILTER_WINDOW    8

/* Split milli-units into whole and two decimals for printing, e.g. 25310 -> 25.31 */
#define WHOLE(x) ((x) / 1000)
#define FRAC(x)  ((((x) < 0) ? -(x) : (x)) % 1000 / 10)

int main(void)
{
struct moving_avg temp_filter;
struct moving_avg hum_filter;
struct env_sample sample;

moving_avg_init(&temp_filter, FILTER_WINDOW);
moving_avg_init(&hum_filter, FILTER_WINDOW);
sim_sensor_init(12345);

LOG_INF("Environment monitor started (period %d ms, filter window %d)",
SAMPLE_PERIOD_MS, FILTER_WINDOW);

while (1) {
sim_sensor_read(&sample);
int32_t temp = moving_avg_update(&temp_filter, sample.temp_mc);
int32_t hum = moving_avg_update(&hum_filter, sample.humidity_mpct);

LOG_INF("temp raw %d.%02d C, filtered %d.%02d C | humidity raw %d.%02d %%, filtered %d.%02d %%",
WHOLE(sample.temp_mc), FRAC(sample.temp_mc), WHOLE(temp), FRAC(temp),
WHOLE(sample.humidity_mpct), FRAC(sample.humidity_mpct), WHOLE(hum), FRAC(hum));

k_msleep(SAMPLE_PERIOD_MS);
}

return 0;
}
