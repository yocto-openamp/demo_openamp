#pragma once

#include <zephyr/drivers/mm/system_mm.h>

#include <cstdint>

namespace soc {

// Converts an address of the technical reference manual, the device tree or
// Linux to the address used by the M4F, for example 0x04201000 -> 0x64201000.
// The translation (RAT) is set up by zephyr: soc/ti/k3/common/cortex_m/soc.c
//
// Zephyr drivers do this conversion by themselves. It is required for direct
// register access: Without it, the M4F stops with a bus error.
inline uintptr_t local_address(uintptr_t system_address) {
    uintptr_t local = 0;
    sys_mm_drv_page_phys_get(reinterpret_cast<void *>(system_address), &local);
    return local;
}

} // namespace soc
