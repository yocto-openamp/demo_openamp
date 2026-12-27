#pragma once

#include <cstdint>

// A minimal TI-SCI client: Requests interrupt routes from the system firmware.
//
// Why not the TI-SCI driver of zephyr: It requires an interrupt for the
// response, and there is no device tree node for the M4F. Here, the response is
// polled. This is sufficient, as the route is requested only once on startup.
namespace tisci {

// Connects 'input' of the interrupt router to 'output'.
// An existing route to 'output' is replaced.
// May only be called by one thread. Blocks for less than 1 ms in the normal case.
// Returns 0 or a negative errno. -EPERM: refused by the system firmware.
int route_interrupt(uint16_t router_device_id, uint16_t input, uint16_t output);

} // namespace tisci
