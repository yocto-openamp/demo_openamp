# Response time on the phyBOARD-Electra AM64x

How to measure the response time of the M4F with the
[response_time_analyzer](https://github.com/hmaerki/response_time_analyzer), and why this requires an interrupt.

**Status 2026-12-27: Design, not implemented yet.** The firmware in this folder is for the Verdin i.MX8M Plus and the
NUCLEO-F722ZE. On the AM64x, the response is planned as part of [demo_rpmsg_am64](../demo_rpmsg_am64/README.md).

## Wiring to the Pico analyzer

| Signal | Pico (analyzer) | phyBOARD-Electra | AM64x |
|---|---|---|---|
| `GPIO_STIMULI` | pin 1, GP0, output | X28 pin 75 | `MCU_GPIO0_14`, input |
| `GPIO_RESPONSE` | pin 2, GP1, input | X28 pin 74 | `MCU_GPIO0_15`, output |
| GND | pin 3 | X28 pin 76 | |

* Both sides use 3.3V: connect directly, keep the wires short.
* `MCU_GPIO0_14` is also the input `IrqX19_7` of `demo_rpmsg_am64`.
* Never drive X28 pin 75 from Linux (`gpioset`) while the Pico is connected: two outputs would work against each other.

Measure, on the PC where the Pico is connected. This takes 20 s:

```bash
mpremote run response_time_analyser.py
```

## What the firmware has to do

The analyzer sets `GPIO_STIMULI` to 1 and measures the time until `GPIO_RESPONSE` is 1.
Then it sets `GPIO_STIMULI` to 0 and waits until `GPIO_RESPONSE` is 0 again.

So the firmware has to copy the input to the output on **both edges**. Only the rising edge is measured.

## Design decision: interrupt, not polling

`demo_rpmsg_am64` polls the input every 1 ms by a kernel timer. This is sufficient to count events, but not to
measure the response time:

| | Response time | Consequence |
|---|---|---|
| Timer, 1 ms (today) | 0 to 1 ms, 0.5 ms on average | Measures the period of the timer, not the response time of the system |
| Timer, faster | up to one period | Same problem, and the timer interrupt loads the CPU permanently |
| Polling in a loop | short | Occupies the CPU: RPMsg and all threads of lower priority stop |
| **Interrupt** | to be measured | CPU load only if there is an edge |

**Decision: interrupt.**

* It is what we want to know: how fast does a real application react, while RPMsg is running?
* It is comparable with the i.MX8M Plus, which uses a GPIO interrupt too:
  [408 ns typical, 736 ns maximum](https://github.com/hmaerki/response_time_analyzer/blob/main/testresults_zephyr_toradex_imx8mp_2026-08-19a/response_simulator_zephyr_hal_1.txt)
  in 106518 measurements.
* `irq_timestamp_us` of `IrqX19_7` gets more accurate, it is up to 1 ms late today.

In the interrupt service routine, the output is set first. Everything else, for example `irq_throttler.irq()`, follows.

### Why polling was chosen in the first place

The zephyr GPIO driver of the AM64x (`gpio_davinci.c`) does not support interrupts. Polling needs no additional driver.

### How the interrupt reaches the M4F

```mermaid
flowchart LR
    pin["X28 pin 75<br/>MCU_GPIO0_14"] --> gpio[MCU_GPIO0]
    gpio -->|input 14| router[MCU_MCU_GPIOMUX_INTROUTER0]
    gpio -->|"inputs 30, 31: whole bank"| router
    router -->|outputs 0 to 3| linux[A53, Linux]
    router -->|outputs 4 to 7| m4f["M4F, NVIC 0 to 3"]
```

* Outputs 4 to 7 of the router are connected to the interrupts 0 to 3 of the M4F, see
  [cslr_intr_mcu_m4fss0_core0.h](https://github.com/TexasInstruments/mcupsdk-core/blob/next/source/drivers/hw_include/am64x_am243x/cslr_intr_mcu_m4fss0_core0.h).
* Linux uses the outputs 0 and 1. There is no conflict.
* The route should be requested from the system firmware (TI-SCI), not by writing the router registers.

## Open points

* **The board froze in a first test.** The test firmware wrote the router register directly from the M4F and created
  up to 100000 edges per second. Linux stopped too, and the board restarted after about one minute.
  The cause is not known yet. Two suspects:
  * the direct access to the router register
  * Linux gets the same edges by the interrupt of the whole bank
* Therefore, the next steps are: route by TI-SCI, then a single edge, then slow pulses, then the analyzer.
