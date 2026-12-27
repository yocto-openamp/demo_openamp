#include "lib_tisci.hpp"

#include "lib_soc_address.hpp"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/sys_io.h>

#include <cerrno>
#include <cstddef>
#include <cstring>

LOG_MODULE_REGISTER(lib_tisci);

namespace {

// The secure proxy transports the messages to and from the system firmware.
// See cslr_soc_baseaddress.h and tisci_sec_proxy.h in TI mcupsdk-core, am64x.
constexpr uintptr_t SEC_PROXY_DATA = 0x4d000000;
constexpr uintptr_t SEC_PROXY_RT = 0x4a600000;
constexpr uintptr_t THREAD_SIZE = 0x1000;
constexpr uint32_t THREAD_M4_RESPONSE = 16;
constexpr uint32_t THREAD_M4_REQUEST = 17;
constexpr uint8_t HOST_ID_M4_0 = 30;

// The first word of a message is reserved for the secure proxy.
constexpr uintptr_t MESSAGE_FIRST = 0x04;
// Accessing the last word sends the message or releases the response.
constexpr uintptr_t MESSAGE_LAST = 0x3c;

constexpr uint32_t STATUS_ERROR = BIT(31);
constexpr uint32_t STATUS_COUNT_MASK = 0xff;

constexpr uint16_t MSG_RM_IRQ_SET = 0x1000;
constexpr uint16_t MSG_RM_IRQ_RELEASE = 0x1001;
constexpr uint32_t FLAG_ACK = BIT(1); // Request: on processed. Response: success
constexpr uint32_t VALID_DST_ID = BIT(0);
constexpr uint32_t VALID_DST_HOST_IRQ = BIT(1);

constexpr uint32_t TIMEOUT_US = 10000;
constexpr uint32_t POLL_US = 5;

struct __attribute__((packed)) Header {
    uint16_t type;
    uint8_t host;
    uint8_t seq;
    uint32_t flags;
};

struct __attribute__((packed)) IrqRequest {
    Header header;
    uint32_t valid_params;
    uint16_t src_id;
    uint16_t src_index;
    uint16_t dst_id;
    uint16_t dst_host_irq;
    uint16_t ia_id;
    uint16_t vint;
    uint16_t global_event;
    uint8_t vint_status_bit_index;
    uint8_t secondary_host;
};
static_assert(sizeof(IrqRequest) == 28);

uintptr_t data_address(uint32_t thread) {
    return soc::local_address(SEC_PROXY_DATA + thread * THREAD_SIZE);
}

uint32_t thread_status(uint32_t thread) {
    return sys_read32(soc::local_address(SEC_PROXY_RT + thread * THREAD_SIZE));
}

// Waits until a message may be sent, respectively has been received.
int wait_thread(uint32_t thread) {
    for (uint32_t waited_us = 0; waited_us < TIMEOUT_US; waited_us += POLL_US) {
        const uint32_t status = thread_status(thread);
        if (status & STATUS_ERROR) {
            return -EIO;
        }
        if (status & STATUS_COUNT_MASK) {
            return 0;
        }
        k_busy_wait(POLL_US);
    }
    return -ETIMEDOUT;
}

int transfer(const IrqRequest &request) {
    int result = wait_thread(THREAD_M4_REQUEST);
    if (result != 0) {
        return result;
    }

    uint32_t words[sizeof(request) / sizeof(uint32_t)];
    std::memcpy(words, &request, sizeof(request));
    const uintptr_t tx = data_address(THREAD_M4_REQUEST);
    for (std::size_t i = 0; i < ARRAY_SIZE(words); i++) {
        sys_write32(words[i], tx + MESSAGE_FIRST + i * sizeof(uint32_t));
    }
    sys_write32(0, tx + MESSAGE_LAST);

    const uintptr_t rx = data_address(THREAD_M4_RESPONSE);
    while (true) {
        result = wait_thread(THREAD_M4_RESPONSE);
        if (result != 0) {
            return result;
        }
        uint32_t response_words[sizeof(Header) / sizeof(uint32_t)];
        for (std::size_t i = 0; i < ARRAY_SIZE(response_words); i++) {
            response_words[i] =
                sys_read32(rx + MESSAGE_FIRST + i * sizeof(uint32_t));
        }
        (void)sys_read32(rx + MESSAGE_LAST);

        Header response;
        std::memcpy(&response, response_words, sizeof(response));
        if (response.type != request.header.type ||
            response.seq != request.header.seq) {
            // Left over, for example from the firmware which ran before.
            continue;
        }
        return (response.flags & FLAG_ACK) ? 0 : -EPERM;
    }
}

} // namespace

namespace tisci {

int route_interrupt(uint16_t router_device_id, uint16_t input,
                    uint16_t output) {
    static uint8_t seq = 0;

    IrqRequest request = {};
    request.header.host = HOST_ID_M4_0;
    request.header.flags = FLAG_ACK;
    request.valid_params = VALID_DST_ID | VALID_DST_HOST_IRQ;
    // Same as Linux: The router is source and destination.
    request.src_id = router_device_id;
    request.src_index = input;
    request.dst_id = router_device_id;
    request.dst_host_irq = output;

    // The route survives a restart of the M4F: Release it first.
    // This is refused if there is no route, which is not an error.
    request.header.type = MSG_RM_IRQ_RELEASE;
    request.header.seq = ++seq;
    int result = transfer(request);
    LOG_INF("Release route %u -> %u: %d", input, output, result);
    if (result != 0 && result != -EPERM) {
        return result;
    }

    request.header.type = MSG_RM_IRQ_SET;
    request.header.seq = ++seq;
    result = transfer(request);
    LOG_INF("Set route %u -> %u: %d", input, output, result);
    return result;
}

} // namespace tisci
