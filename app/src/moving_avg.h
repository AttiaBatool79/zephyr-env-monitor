#ifndef MOVING_AVG_H_
#define MOVING_AVG_H_

#include <stddef.h>
#include <stdint.h>

#define MOVING_AVG_MAX_WINDOW 16

/* Fixed-size moving average over int32 samples (no dynamic memory). */
struct moving_avg {
int32_t samples[MOVING_AVG_MAX_WINDOW];
int32_t sum;
size_t window;
size_t count;
size_t next;
};

/* Returns 0 on success, -EINVAL if window is 0 or above MOVING_AVG_MAX_WINDOW. */
int moving_avg_init(struct moving_avg *f, size_t window);

/* Adds a sample and returns the average of the last `window` samples. */
int32_t moving_avg_update(struct moving_avg *f, int32_t sample);

#endif /* MOVING_AVG_H_ */
