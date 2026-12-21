/*
 * Simulated temperature / humidity sensor.
 * Temperature moves slowly between 22 C and 34 C (a triangle wave over
 * 60 readings) with small random noise; humidity moves the opposite way.
 */
#include "sim_sensor.h"

#define TEMP_MIN_MC      22000
#define TEMP_MAX_MC      34000
#define HUM_MIN_MPCT     40000
#define HUM_MAX_MPCT     60000
#define HALF_PERIOD      30       /* readings from min to max */
#define TEMP_NOISE_MC    400      /* +/- noise */
#define HUM_NOISE_MPCT   800

static uint32_t rng_state;
static uint32_t step;

/* Small linear congruential generator, enough for test noise. */
static int32_t noise(int32_t amplitude)
{
rng_state = rng_state * 1664525u + 1013904223u;
return (int32_t)(rng_state >> 16) % (2 * amplitude + 1) - amplitude;
}

void sim_sensor_init(uint32_t seed)
{
rng_state = seed;
step = 0;
}

void sim_sensor_read(struct env_sample *out)
{
uint32_t pos = step % (2 * HALF_PERIOD);
int32_t ramp = (pos < HALF_PERIOD) ? (int32_t)pos : (int32_t)(2 * HALF_PERIOD - pos);

out->temp_mc = TEMP_MIN_MC + ramp * (TEMP_MAX_MC - TEMP_MIN_MC) / HALF_PERIOD
       + noise(TEMP_NOISE_MC);
out->humidity_mpct = HUM_MAX_MPCT - ramp * (HUM_MAX_MPCT - HUM_MIN_MPCT) / HALF_PERIOD
     + noise(HUM_NOISE_MPCT);
step++;
}
