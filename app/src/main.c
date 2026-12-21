#include <errno.h>
#include <stdlib.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/shell/shell.h>

#include "alarm.h"
#include "moving_avg.h"
#include "sim_sensor.h"

LOG_MODULE_REGISTER(env_monitor, LOG_LEVEL_INF);

#define SAMPLE_PERIOD_MS      1000
#define FILTER_WINDOW         8
#define LOG_EVERY_N_SAMPLES   10
#define DEFAULT_THRESHOLD_MC  30000   /* 30 C */
#define DEFAULT_HYSTERESIS_MC 1000    /* 1 C */
#define MAX_THRESHOLD_C       80
#define MAX_HYSTERESIS_C      10

/* Split milli-units into whole and two decimals for printing, e.g. 25310 -> 25.31 */
#define WHOLE(x) ((x) / 1000)
#define FRAC(x)  ((((x) < 0) ? -(x) : (x)) % 1000 / 10)

/* Shared between the sampling loop and the shell thread, protected by state_lock. */
struct monitor_state {
struct env_sample raw;
int32_t temp_mc;
int32_t hum_mpct;
uint32_t samples;
struct alarm temp_alarm;
};

static struct monitor_state state;
static K_MUTEX_DEFINE(state_lock);

/* ---------- Shell commands ---------- */

static int parse_celsius(const struct shell *sh, const char *arg, long min_c, long max_c,
 int32_t *out_mc)
{
char *end;
long value = strtol(arg, &end, 10);

if (*arg == '\0' || *end != '\0' || value < min_c || value > max_c) {
shell_error(sh, "Enter a whole number from %ld to %ld", min_c, max_c);
return -EINVAL;
}

*out_mc = (int32_t)value * 1000;
return 0;
}

static int cmd_status(const struct shell *sh, size_t argc, char **argv)
{
ARG_UNUSED(argc);
ARG_UNUSED(argv);

k_mutex_lock(&state_lock, K_FOREVER);
struct monitor_state snap = state;
k_mutex_unlock(&state_lock);

shell_print(sh, "Samples:     %u", snap.samples);
shell_print(sh, "Temperature: %d.%02d C (raw %d.%02d C)",
    WHOLE(snap.temp_mc), FRAC(snap.temp_mc),
    WHOLE(snap.raw.temp_mc), FRAC(snap.raw.temp_mc));
shell_print(sh, "Humidity:    %d.%02d %% (raw %d.%02d %%)",
    WHOLE(snap.hum_mpct), FRAC(snap.hum_mpct),
    WHOLE(snap.raw.humidity_mpct), FRAC(snap.raw.humidity_mpct));
shell_print(sh, "Alarm:       %s (on at %d C, off below %d.%02d C)",
    snap.temp_alarm.active ? "ON" : "off",
    WHOLE(snap.temp_alarm.on_threshold),
    WHOLE(snap.temp_alarm.on_threshold - snap.temp_alarm.hysteresis),
    FRAC(snap.temp_alarm.on_threshold - snap.temp_alarm.hysteresis));
return 0;
}

static int cmd_threshold(const struct shell *sh, size_t argc, char **argv)
{
int32_t threshold_mc;

ARG_UNUSED(argc);
if (parse_celsius(sh, argv[1], 0, MAX_THRESHOLD_C, &threshold_mc) != 0) {
return -EINVAL;
}

k_mutex_lock(&state_lock, K_FOREVER);
alarm_configure(&state.temp_alarm, threshold_mc, state.temp_alarm.hysteresis);
k_mutex_unlock(&state_lock);

shell_print(sh, "Alarm threshold set to %d C", WHOLE(threshold_mc));
return 0;
}

static int cmd_hysteresis(const struct shell *sh, size_t argc, char **argv)
{
int32_t hysteresis_mc;

ARG_UNUSED(argc);
if (parse_celsius(sh, argv[1], 0, MAX_HYSTERESIS_C, &hysteresis_mc) != 0) {
return -EINVAL;
}

k_mutex_lock(&state_lock, K_FOREVER);
alarm_configure(&state.temp_alarm, state.temp_alarm.on_threshold, hysteresis_mc);
k_mutex_unlock(&state_lock);

shell_print(sh, "Alarm hysteresis set to %d C", WHOLE(hysteresis_mc));
return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(envmon_cmds,
SHELL_CMD(status, NULL, "Show the latest readings and alarm state", cmd_status),
SHELL_CMD_ARG(threshold, NULL, "Set the alarm threshold: threshold <C>", cmd_threshold, 2, 0),
SHELL_CMD_ARG(hysteresis, NULL, "Set the alarm hysteresis: hysteresis <C>", cmd_hysteresis,
      2, 0),
SHELL_SUBCMD_SET_END);

SHELL_CMD_REGISTER(envmon, &envmon_cmds, "Environment monitor commands", NULL);

/* ---------- Sampling loop ---------- */

int main(void)
{
struct moving_avg temp_filter;
struct moving_avg hum_filter;

moving_avg_init(&temp_filter, FILTER_WINDOW);
moving_avg_init(&hum_filter, FILTER_WINDOW);
sim_sensor_init(12345);
alarm_init(&state.temp_alarm, DEFAULT_THRESHOLD_MC, DEFAULT_HYSTERESIS_MC);

LOG_INF("Environment monitor started (period %d ms, filter window %d)",
SAMPLE_PERIOD_MS, FILTER_WINDOW);
LOG_INF("Type 'envmon status' or 'envmon threshold <C>'");

while (1) {
struct env_sample raw;

sim_sensor_read(&raw);
int32_t temp = moving_avg_update(&temp_filter, raw.temp_mc);
int32_t hum = moving_avg_update(&hum_filter, raw.humidity_mpct);

k_mutex_lock(&state_lock, K_FOREVER);
state.raw = raw;
state.temp_mc = temp;
state.hum_mpct = hum;
state.samples++;
bool changed = alarm_update(&state.temp_alarm, temp);
bool active = state.temp_alarm.active;
uint32_t count = state.samples;
k_mutex_unlock(&state_lock);

if (changed && active) {
LOG_WRN("ALARM ON: temperature %d.%02d C", WHOLE(temp), FRAC(temp));
} else if (changed) {
LOG_INF("Alarm cleared: temperature %d.%02d C", WHOLE(temp), FRAC(temp));
}

if (count % LOG_EVERY_N_SAMPLES == 0) {
LOG_INF("temp %d.%02d C, humidity %d.%02d %%, alarm %s",
WHOLE(temp), FRAC(temp), WHOLE(hum), FRAC(hum),
active ? "ON" : "off");
}

k_msleep(SAMPLE_PERIOD_MS);
}

return 0;
}
