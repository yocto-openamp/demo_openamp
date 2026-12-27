#pragma once

#include <cstdint>

namespace commands {

// These must match util_messages_to_A53.py.
enum class MSG_ID_M7_to_A53 : uint8_t {
    STATUS = 1,
    // 2: was IMU_STATUS
    IRQ_X19_7 = 3,
};

} // namespace commands
