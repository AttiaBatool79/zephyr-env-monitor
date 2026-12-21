#ifndef ALARM_H_
#define ALARM_H_

#include <stdbool.h>
#include <stdint.h>

/*
 * Threshold alarm with hysteresis.
 * Turns ON when value >= on_threshold.
 * Turns OFF only when value < on_threshold - hysteresis.
 */
struct alarm {
int32_t on_threshold;
int32_t hysteresis;
bool active;
};

void alarm_init(struct alarm *a, int32_t on_threshold, int32_t hysteresis);

/* Changes the limits without changing the current state. */
void alarm_configure(struct alarm *a, int32_t on_threshold, int32_t hysteresis);

/* Feeds a new value. Returns true if the alarm state changed. */
bool alarm_update(struct alarm *a, int32_t value);

#endif /* ALARM_H_ */
