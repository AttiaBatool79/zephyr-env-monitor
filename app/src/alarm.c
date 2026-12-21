#include "alarm.h"

void alarm_init(struct alarm *a, int32_t on_threshold, int32_t hysteresis)
{
a->active = false;
alarm_configure(a, on_threshold, hysteresis);
}

void alarm_configure(struct alarm *a, int32_t on_threshold, int32_t hysteresis)
{
a->on_threshold = on_threshold;
a->hysteresis = (hysteresis < 0) ? 0 : hysteresis;
}

bool alarm_update(struct alarm *a, int32_t value)
{
if (!a->active && value >= a->on_threshold) {
a->active = true;
return true;
}

if (a->active && value < a->on_threshold - a->hysteresis) {
a->active = false;
return true;
}

return false;
}
