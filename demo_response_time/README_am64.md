# Response time on the phyBOARD-Electra AM64x

How to measure the response time of the M4F with the
[response_time_analyzer](https://github.com/hmaerki/response_time_analyzer), and why this requires an interrupt.

**Status 2026-12-27: Implemented in [demo_rpmsg_am64](../demo_rpmsg_am64/README.md) and measured.** The firmware in this
folder is for the Verdin i.MX8M Plus and the NUCLEO-F722ZE.

## Results

**The M4F typically responds in 0.4 us. The slowest response seen was 3.2 us.**

| | Measurements | Typical | Slowest |
|---|---|---|---|
| AM64x, firmware only | 163430 | 400 to 416 ns | 0.82 us |
| AM64x, python application and RPMsg running | 163428 | 400 to 416 ns | 2.0 us |
| i.MX8M Plus, for comparison | 106518 | 800 to 816 ns | 1.5 us |

Data: [AM64x](https://github.com/hmaerki/response_time_analyzer/tree/main/testresults_zephyr_phytec_am64_M4F_2026-12-27a),
[i.MX8M Plus](https://github.com/hmaerki/response_time_analyzer/tree/main/testresults_zephyr_toradex_imx8mp_2026-08-19a)

* **The times in these data files have to be multiplied by 2**, which is already done in the table above.
  `response_time_analyser.py` reported half of the time. This is fixed on the branch
  [fix_bin_width](https://github.com/hmaerki/response_time_analyzer/tree/fix_bin_width).
* Slow responses are rare, 1 to 18 per run of 20 s. Therefore, the slowest one differs from run to run: The 3.2 us are
  from another run, which is not in the data files. The reason for the slow responses is not known.
* The load by RPMsg was low, about 2 messages per second.
* The comparison is not only about the hardware: The firmware of the AM64x accesses the GPIO registers directly, the one
  of the i.MX8M Plus uses the GPIO driver of zephyr.

## Wiring to the Pico analyzer

| Signal | Pico (analyzer) | phyBOARD-Electra | AM64x |
|---|---|---|---|
| `GPIO_STIMULI` | pin 1, GP0, output | X28 pin 75 | `MCU_GPIO0_14`, input |
| `GPIO_RESPONSE` | pin 2, GP1, input | X28 pin 74 | `MCU_GPIO0_15`, output |
| GND | pin 3 | X28 pin 76 | |

* Both sides use 3.3V: connect directly, keep the wires short.
* Solder jumper J2 on the SOM selects the level of both signals: 1+2 is 3.3V (default), 2+3 is 1.8V.
  Verify before connecting the Pico.
* X28 pin 79 is the input voltage of the board, pin 80 is 5V: Do not connect them by accident.
* `MCU_GPIO0_14` is also the input `IrqX19_7` of `demo_rpmsg_am64`.
* Never drive X28 pin 75 from Linux (`gpioset`) while the Pico is connected: two outputs would work against each other.

### Orientation of X28

PCB 1566.2, component side up, X28 along the top edge, power connectors X5 and X29 at the top left:

```
 ================ board edge ===================================
 power    80  78 [76][74] 72  70  ...  6   4   2     outer row, even
 X5/X29   79  77 [75] 73  71  69  ...  5   3  (1)    inner row, odd
              ^ mounting hole X25              ^ pin 1
```

* Pin 1 is in the inner row, at the end far from the power connectors.
* The three wires are at the end of the power connectors. Pins 79 and 80 are the first pair at this end!

Verify with a multimeter before connecting the Pico:

* Board off: pins 73 and 76 are connected to the mounting hole X25 (GND).
* Board on, against GND: pin 1 is 3.3V, pin 2 is 5V.

### Measure

Load the firmware on the board: `demo_rpmsg_am64/run_2_load_firmware.sh`. Python is not required.

Measure, on the PC where the Pico is connected. This takes 20 s:

```bash
mpremote run response_time_analyser.py
```

## What the firmware has to do

The analyzer sets `GPIO_STIMULI` to 1 and measures the time until `GPIO_RESPONSE` is 1.
Then it sets `GPIO_STIMULI` to 0 and waits until `GPIO_RESPONSE` is 0 again.

So the firmware has to copy the input to the output on **both edges**. Only the rising edge is measured.

## Design decision: interrupt, not polling

The first version of `demo_rpmsg_am64` polled the input every 1 ms by a kernel timer. This is sufficient to count
events, but not to measure the response time:

| | Response time | Consequence |
|---|---|---|
| Timer, 1 ms (first version) | 0 to 1 ms, 0.5 ms on average | Measures the period of the timer, not the response time of the system |
| Timer, faster | up to one period | Same problem, and the timer interrupt loads the CPU permanently |
| Polling in a loop | short | Occupies the CPU: RPMsg and all threads of lower priority stop |
| **Interrupt** | 0.4 us typical | CPU load only if there is an edge |

**Decision: interrupt.**

* It is what we want to know: how fast does a real application react, while RPMsg is running?
* It is comparable with the i.MX8M Plus, which uses a GPIO interrupt too.
* `irq_timestamp_us` of `IrqX19_7` gets more accurate, it was up to 1 ms late.

In the interrupt service routine, the output is set first. Everything else, for example `irq_throttler.irq()`, follows.

### Why polling was chosen in the first place

The zephyr GPIO driver of the AM64x (`gpio_davinci.c`) does not support interrupts. Polling needs no additional code.
Now, `main.cpp` configures the interrupt by direct register access.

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
* The route is requested from the system firmware (TI-SCI), see `demo_rpmsg_am64/zephyr/src/lib_tisci.cpp`.
* Linux gets the same edges by the interrupt of the whole bank and ignores them.

## Addresses: Linux and the M4F differ

Zephyr maps the peripherals to other addresses on the M4F (RAT), for example `MCU_GPIO0` from `0x04201000` to
`0x64201000`. Zephyr drivers convert the address. Direct register access has to do the same, see
`demo_rpmsg_am64/zephyr/src/lib_soc_address.hpp`. Otherwise, the M4F stops with a bus error.

This caused the freeze of the board in the first tests:

* The test firmware used the addresses of Linux. The M4F stopped with a bus error.
* The log was in the memory of the M4F. Linux froze when reading it, and the watchdog restarted the board.

Now, the log is in the shared DDR memory: It may be read after a crash too and shows the reason.

## Tests

Without the Pico: Linux switched the internal pull resistor of the input and observed the response pin.

* 22211 pulses, up to 93000 edges per second: the response followed every edge.
* While RPMsg was running, `irq_counter` was 22211 too.

## Open points

* Find the reason for the rare slow responses.
* If the pin is used while another firmware runs on the M4F: The edges stay enabled in `MCU_GPIO0` until the next reboot.
  Linux continues to get the interrupts, which is harmless.
