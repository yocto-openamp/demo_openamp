#include "generated_git_version.hpp"
// Keep this order: generated_m7_status_struct.hpp references the other structs.
#include "generated_m7_status_channel_struct.hpp"
#include "generated_m7_status_zephyr_struct.hpp"
#include "generated_m7_status_struct.hpp"
#include "lib_irq_throttler.hpp"
#include "lib_rpmsg.hpp"
#include "lib_soc_address.hpp"
#include "lib_tisci.hpp"
#include "messages.hpp"
#include "messages_to_A53.hpp"

#include <zephyr/drivers/gpio.h>
#include <zephyr/irq.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/sys_io.h>

#include <cmsis_core.h>

#include <cstdint>
#include <cstring>

LOG_MODULE_REGISTER(demo_rpmsg_am64);

#define APP_TASK_STACK_SIZE 2048

namespace {

constexpr int32_t M7_STATUS_INTERVAL_MS = 1000;

static_assert(sizeof(GIT_VERSION) <= sizeof(ModelM7Status_t::git_commit),
              "GIT_VERSION does not fit into git_commit");

K_SEM_DEFINE(cmd_ready, 0, 1);

rpmsg::Transport transport;

int echo(rpmsg::Endpoint &endpoint_cmd, const void *data, std::size_t size,
         std::uint32_t, void *) {
    LOG_INF("RPMsg received %u bytes: '%.*s'", static_cast<unsigned int>(size),
            static_cast<int>(size), static_cast<const char *>(data));
    k_sem_give(&cmd_ready);
    return endpoint_cmd.send(data, size);
}

rpmsg::Endpoint endpoint_cmd{"rpmsg-emw-CMD", echo};

// See lib_irq_throttler_AGENT.md.
IrqThrottler irq_throttler_timing_trig{
    endpoint_cmd,
    {
        .irq_min_interval_us = 500000,
        .livesign_min_delay_us = 5000000,
        .message_id = commands::MSG_ID_M7_to_A53::IRQ_X19_7,
    }};

// The IrqX19_7 input and the response output, see
// prj_phyboard_electra_m4.overlay.
const gpio_dt_spec irq_x19_7_input =
    GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), irq_x19_7_gpios);
const gpio_dt_spec response_output =
    GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), response_gpios);

#define IRQ_X19_7_GPIO_NODE DT_GPIO_CTLR(DT_PATH(zephyr_user), irq_x19_7_gpios)
BUILD_ASSERT(DT_SAME_NODE(IRQ_X19_7_GPIO_NODE,
                          DT_GPIO_CTLR(DT_PATH(zephyr_user), response_gpios)),
             "The interrupt service routine requires both pins on one port");
BUILD_ASSERT(DT_SAME_NODE(IRQ_X19_7_GPIO_NODE, DT_NODELABEL(mcu_gpio0)),
             "The interrupt router below belongs to mcu_gpio0");

// The GPIO driver of the AM64x (gpio_davinci.c) does not support interrupts:
// The interrupt is configured here.
//   MCU_GPIO0_14 -> router input 14 -> router output 4 -> NVIC 0 of the M4F
// See ../../../demo_response_time/README_am64.md
constexpr uint16_t ROUTER_DEVICE_ID = 5; // MCU_MCU_GPIOMUX_INTROUTER0
constexpr uint16_t ROUTER_INPUT =
    DT_GPIO_PIN(DT_PATH(zephyr_user), irq_x19_7_gpios);
constexpr uint16_t ROUTER_OUTPUT = 4; // 4 to 7 belong to the M4F
#define IRQ_X19_7_NVIC 0
#define IRQ_X19_7_PRIORITY 0

constexpr uint32_t PIN_IRQ_X19_7 =
    BIT(DT_GPIO_PIN(DT_PATH(zephyr_user), irq_x19_7_gpios));
constexpr uint32_t PIN_RESPONSE =
    BIT(DT_GPIO_PIN(DT_PATH(zephyr_user), response_gpios));

// Offsets to the address in the device tree
constexpr int32_t GPIO_BINTEN = -0x08;
constexpr int32_t GPIO_SET_DATA = 0x08;
constexpr int32_t GPIO_CLR_DATA = 0x0c;
constexpr int32_t GPIO_IN_DATA = 0x10;
constexpr int32_t GPIO_SET_RIS_TRIG = 0x14;
constexpr int32_t GPIO_SET_FAL_TRIG = 0x1c;
constexpr int32_t GPIO_INTSTAT = 0x24;

// Set by irq_x19_7_init(), before the interrupt is enabled.
mem_addr_t gpio_base = 0;

uint32_t gpio_read(int32_t offset) { return sys_read32(gpio_base + offset); }

void gpio_write(int32_t offset, uint32_t value) {
    sys_write32(value, gpio_base + offset);
}

bool irq_x19_7_read() { return gpio_read(GPIO_IN_DATA) & PIN_IRQ_X19_7; }

void response_write(bool level) {
    gpio_write(level ? GPIO_SET_DATA : GPIO_CLR_DATA, PIN_RESPONSE);
}

bool irq_x19_7_last_level = false;

// Called on both edges. Registers are accessed directly and the response is
// written first: The response time is measured by the response_time_analyzer.
void irq_x19_7_isr(const void *) {
    bool level = irq_x19_7_read();
    while (true) {
        response_write(level);
        gpio_write(GPIO_INTSTAT, PIN_IRQ_X19_7);

        if (level && !irq_x19_7_last_level) {
            irq_throttler_timing_trig.irq();
        }
        irq_x19_7_last_level = level;

        // The input may have changed since it was read.
        const bool level_now = irq_x19_7_read();
        if (level_now == level) {
            return;
        }
        level = level_now;
    }
}

int irq_x19_7_init() {
    if (!gpio_is_ready_dt(&irq_x19_7_input) ||
        !gpio_is_ready_dt(&response_output)) {
        LOG_ERR("IrqX19_7 GPIO device is not ready");
        return -ENODEV;
    }

    gpio_base = soc::local_address(DT_REG_ADDR(IRQ_X19_7_GPIO_NODE));

    int result = gpio_pin_configure_dt(&irq_x19_7_input, GPIO_INPUT);
    if (result != 0) {
        LOG_ERR("IrqX19_7 GPIO configure failed: %d", result);
        return result;
    }
    result = gpio_pin_configure_dt(&response_output, GPIO_OUTPUT_INACTIVE);
    if (result != 0) {
        LOG_ERR("Response GPIO configure failed: %d", result);
        return result;
    }

    result = tisci::route_interrupt(ROUTER_DEVICE_ID, ROUTER_INPUT, ROUTER_OUTPUT);
    if (result != 0) {
        LOG_ERR("IrqX19_7 interrupt route failed: %d", result);
        return result;
    }

    IRQ_CONNECT(IRQ_X19_7_NVIC, IRQ_X19_7_PRIORITY, irq_x19_7_isr, NULL, 0);

    // No edge if the input is high on startup.
    irq_x19_7_last_level = irq_x19_7_read();
    response_write(irq_x19_7_last_level);

    gpio_write(GPIO_INTSTAT, PIN_IRQ_X19_7);
    // Linux enables the interrupts of all banks too.
    gpio_write(GPIO_BINTEN, gpio_read(GPIO_BINTEN) | BIT(0));
    NVIC_ClearPendingIRQ(static_cast<IRQn_Type>(IRQ_X19_7_NVIC));
    irq_enable(IRQ_X19_7_NVIC);
    gpio_write(GPIO_SET_RIS_TRIG, PIN_IRQ_X19_7);
    gpio_write(GPIO_SET_FAL_TRIG, PIN_IRQ_X19_7);

    LOG_INF("IrqX19_7 ready (port=%s pin=%d, response pin=%d), interrupt",
            irq_x19_7_input.port->name, irq_x19_7_input.pin,
            response_output.pin);
    return 0;
}

void rpmsg_manager(void *, void *, void *) {
    if (transport.initialize() != 0) {
        return;
    }
    transport.process_messages();
}

ModelM7StatusChannel_t channel_status(const rpmsg::Endpoint &endpoint) {
    const rpmsg::Counters counters = endpoint.counters();
    return {counters.tx_ok, counters.tx_err, counters.tx_last_err,
            counters.rx_ok};
}

void send_m7_status() {
    // Sent 1:1 over RPMsg: the msg_header followed by the generated M7 status.
    struct __attribute__((packed)) {
        commands::msg_header header;
        ModelM7Status_t status;
    } msg = {};
    msg.header.msg_id =
        static_cast<int16_t>(commands::MSG_ID_M7_to_A53::STATUS);
    msg.header.msg_size = sizeof(msg);
    std::memcpy(msg.status.git_commit, GIT_VERSION, sizeof(GIT_VERSION));
    msg.status.status_zephyr.mailbox_notify_err = transport.mailbox_notify_err();
    msg.status.status_zephyr.mailbox_last_error_code =
        transport.mailbox_last_error_code();
    msg.status.status_zephyr.mailbox_notify_coalesced =
        transport.mailbox_notify_coalesced();
    msg.status.channel_cmd = channel_status(endpoint_cmd);

    const int result = endpoint_cmd.send(&msg, sizeof(msg));
    if (result < 0) {
        LOG_WRN("Could not send M7 status: %d", result);
    } else if (static_cast<std::size_t>(result) != sizeof(msg)) {
        LOG_WRN("Incomplete M7 status: %d of %u bytes", result,
                static_cast<unsigned int>(sizeof(msg)));
    }
}

void m7_status_runner(void *, void *, void *) {
    // The first Linux message lets OpenAMP learn the CMD return address.
    k_sem_take(&cmd_ready, K_FOREVER);

    while (true) {
        // Sleep first to stay out of the Linux ping-pong on this channel.
        k_sleep(K_MSEC(M7_STATUS_INTERVAL_MS));
        send_m7_status();
    }
}

K_THREAD_DEFINE(rpmsg_manager_thread, APP_TASK_STACK_SIZE, rpmsg_manager, NULL, NULL, NULL,
                K_PRIO_COOP(8), 0, SYS_FOREVER_MS);
K_THREAD_DEFINE(m7_status_thread, APP_TASK_STACK_SIZE, m7_status_runner, NULL,
                NULL, NULL, K_PRIO_PREEMPT(1), 0, SYS_FOREVER_MS);

} // namespace

int main(void) {
    LOG_INF("Starting phyBOARD-Electra AM64x M4F OpenAMP RpMsg demo");

    k_thread_start(rpmsg_manager_thread);

    int result = transport.attach(endpoint_cmd);
    if (result != 0) {
        LOG_ERR("Could not create CMD RPMsg endpoint_cmd: %d", result);
    } else {
        LOG_INF("Linux RPMsg App endpoint_cmd is ready");
    }

    k_thread_start(m7_status_thread);

    result = irq_x19_7_init();
    if (result != 0) {
        LOG_ERR("Could not initialize IrqX19_7: %d", result);
    }

    if (true) {
        k_sleep(K_FOREVER);
    } else {
        k_sleep(K_SECONDS(5));
    
        LOG_INF("Done");
    }

    return 0;
}
