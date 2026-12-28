# App EMW

This demo uses a zephyr app on the M7 side and some python code on the linux side.

## Prepare uv

```bash
cd app_emw
uv venv
. .venv/bin/activate
uv sync --all-extras
```

## Build and run

```bash
./run_0_codegeneration.sh
./run_1_build_full.sh
sudo bash ./run_2_start.sh        # console
sudo bash ./run_2_start_gui.sh    # web GUI
```

The start scripts require root: They load the firmware on the M7.

Web GUI: On the PC `ssh -L 8000:localhost:8000 torizon@<board>`, then open http://localhost:8000

## Log of the zephyr application

```bash
tio --baudrate=115200 /dev/ttyUSB0 # External UART
tio --baudrate=115200 /dev/ttymxc1 # Internal UART loopback

# or
stty -F /dev/ttymxc1 115200 raw -echo
cat /dev/ttymxc1 | tee /tmp/app_emw-uart.log

*** Booting Zephyr OS build 4.4.99 ***
[00:00:00.003,000] <inf> app_emw: Starting Verdin iMX8MP OpenAMP RpMsg demo
[00:00:00.516,000] <inf> app_emw: Linux RPMsg App endpoint_cmd is ready
[00:00:00.960,000] <inf> app_emw: RPMsg received 21 bytes: 'LINUX sending rpmsg 0'
[00:00:00.968,000] <inf> app_emw: RPMsg received 21 bytes: 'LINUX sending rpmsg 1'
[00:00:00.976,000] <inf> app_emw: RPMsg received 21 bytes: 'LINUX sending rpmsg 2'
```
