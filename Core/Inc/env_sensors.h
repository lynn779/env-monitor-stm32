#ifndef ENV_SENSORS_H
#define ENV_SENSORS_H
#include "env_state.h"

/* Zero-initialize once, then retain between polls in the sensor task. */
void Sensors_Poll(EnvSample *sample);
#endif
