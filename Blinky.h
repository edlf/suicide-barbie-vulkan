#ifndef BLINKY_H_
#define BLINKY_H_

#include <stdint.h>

// The beat synchronised flashes of the demo, taken from the PSP release.
// A positive intensity flashes the returned color, a negative one fades to black.
// The color is packed as ARGB: blue in the lowest byte.
float blinkyIntensity(float demoTime, uint32_t& color);

#endif // BLINKY_H_
