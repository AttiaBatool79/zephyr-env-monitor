#include "moving_avg.h"

#include <errno.h>
#include <string.h>

int moving_avg_init(struct moving_avg *f, size_t window)
{
if (f == NULL || window == 0 || window > MOVING_AVG_MAX_WINDOW) {
return -EINVAL;
}

memset(f, 0, sizeof(*f));
f->window = window;
return 0;
}

int32_t moving_avg_update(struct moving_avg *f, int32_t sample)
{
if (f->count < f->window) {
f->count++;
} else {
f->sum -= f->samples[f->next];   /* drop the oldest sample */
}

f->samples[f->next] = sample;
f->sum += sample;
f->next = (f->next + 1) % f->window;

return f->sum / (int32_t)f->count;
}
