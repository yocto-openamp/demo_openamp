# demo_rpmsg_am64

This demo uses a zephyr app on the M4F and some python code on the linux side.

Board: phyBOARD-Electra AM64x (PHYTEC), in zephyr `phyboard_electra/am6442/m4`.

Based on [app_emw](../app_emw/README.md) for the Verdin i.MX8M Plus (Toradex), without the IMU.

"M7" in names and topics, for example `ModelM7Status` or `/m7/status`, is the M4F on this board.
The names are the same as in `app_emw`.

## On the PC: Build the zephyr application

```bash
cd demo_rpmsg_am64
uv venv
uv sync --all-extras
./run_0_codegeneration.sh
./run_1_build_full.sh
./run_1_deploy.sh    # copies demo_rpmsg.elf to app@am64xx.local:/home/app/firmware
```

## On the board: Prepare python

`ssh app@am64xx.local`

```bash
cd /home/app
git clone https://github.com/yocto-openamp/demo_openamp
cd demo_openamp/demo_rpmsg_am64
uv venv --managed-python --python 3.13
uv sync
```

`--managed-python`: The python of the image is not complete, `tomllib` is missing.

## On the board: Run

```bash
cd /home/app/demo_openamp/demo_rpmsg_am64
./run_2_start.sh        # console
./run_2_start_gui.sh    # web GUI
```

Web GUI: On the PC `ssh -L 8000:localhost:8000 app@am64xx.local`, then open http://localhost:8000

`run_2_load_firmware.sh` stops the "PHYTEC Demo Firmware", which Linux starts on the M4F on boot,
and starts `demo_rpmsg.elf`. After a reboot, the PHYTEC firmware is running again.

```
Exchanging 3 messages through /dev/rpmsg0
incoming msg 1: b'LINUX sending rpmsg 0'
...
M7 channel CMD: tx_ok=4 tx_err=0 tx_last_err=0 rx_ok=3
IrqX19_7 interrupt: irq_timestamp_us=5111902 irq_counter=1 irq_dropped_counter=0
```

## Log of the zephyr application

The log is in the remoteproc trace buffer (4 kBytes, overwritten from the beginning when full).
The number of the remoteproc may change, `run_2_load_firmware.sh` prints the path.

```bash
sudo cat /sys/kernel/debug/remoteproc/remoteproc2/trace0

*** Booting Zephyr OS build 4.5.99 ***
[00:00:00.000,000] <inf> demo_rpmsg_am64: Starting phyBOARD-Electra AM64x M4F OpenAMP RpMsg demo
[00:00:00.015,000] <inf> demo_rpmsg_am64: Linux RPMsg App endpoint_cmd is ready
[00:00:00.015,000] <inf> lib_tisci: Release route 14 -> 4: -1
[00:00:00.016,000] <inf> lib_tisci: Set route 14 -> 4: 0
[00:00:00.016,000] <inf> demo_rpmsg_am64: IrqX19_7 ready (port=gpio@4201010 pin=14, response pin=15), interrupt
```

`Release route ...: -1` is expected on the first start: There is no route yet.

`Could not send irq message: -2003` is expected if python connects later than 5s after the start:
The M4F does not know the address of the linux endpoint yet.

## IrqX19_7

| Signal | Pin | |
|---|---|---|
| `MCU_GPIO0_14` (`X_MCU_UART1_RX`) | X28 pin 75 | 3.3V, internal pull-down, rising edge |
| `MCU_GPIO0_15` (`X_MCU_UART1_TX`) | X28 pin 74 | 3.3V, output, follows the input |
| GND | X28 pin 76 | |

Both edges create an interrupt on the M4F. The rising edges are counted.
The output is used to measure the response time, see
[README_am64.md](../demo_response_time/README_am64.md).

Test without wiring, by the internal pull resistor:

```bash
sudo devmem2 0x04084038 w 0x00060007    # pull-up
sudo devmem2 0x04084038 w 0x00040007    # pull-down
```

Or Linux may drive the same pin. **Only if nothing is connected to X28 pin 75!**

```bash
sudo gpioset -t 20ms,0 -c gpiochip0 14=1    # pulse
sudo gpioget -c gpiochip0 14                # back to input
```
