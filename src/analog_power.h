#ifndef ANALOG_POWER_H
#define ANALOG_POWER_H

#include <stdint.h>

// At boot, hold the switched supply off for at least off_ms, then wait for it to settle.
void analog_power_init(uint32_t off_ms);

#endif // ANALOG_POWER_H
