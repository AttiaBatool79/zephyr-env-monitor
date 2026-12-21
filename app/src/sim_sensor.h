#ifndef SIM_SENSOR_H_
#define SIM_SENSOR_H_

#include <stdint.h>

/* One reading: temperature in milli-degrees C, humidity in milli-percent. */
struct env_sample {
int32_t temp_mc;
int32_t humidity_mpct;
};

void sim_sensor_init(uint32_t seed);
void sim_sensor_read(struct env_sample *out);

#endif /* SIM_SENSOR_H_ */
