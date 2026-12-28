# Demo response time

A zephyr application which copies an input pin to an output pin in a GPIO interrupt.
The [response_time_analyzer](https://github.com/hmaerki/response_time_analyzer) measures how long this takes.
In addition, a LED blinks.

| Board | Input | Output | Overlay |
|---|---|---|---|
| Verdin i.MX8M Plus, core M7 | GPIO1_IO05 | GPIO1_IO06 | `zephyr/prj_verdin_imx8mp.overlay` |
| NUCLEO-F722ZE | PF15 | PE13 | `zephyr/prj_nucleo_f722ze.overlay` |

The phyBOARD-Electra AM64x uses the firmware of `demo_rpmsg_am64` instead. Wiring, results and design decisions:
[README_am64.md](./README_am64.md).

LEDs of the Mallow carrier board: [README_leds.md](./README_leds.md).

## Verdin i.MX8M Plus

```bash
./run_1_build_imx8mp_full.sh
sudo bash ./run_2_start-root.sh    # root: loads the firmware on the M7
```

## NUCLEO-F722ZE

```bash
./run_1_build_nucleo_full.sh
./run_2_flash_nucleo.sh
```
