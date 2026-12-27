#!/usr/bin/env bash
# On the board: Stop the firmware running on the M4F and start the zephyr application.
#
# On boot, Linux starts the "PHYTEC Demo Firmware" on the M4F. It is stopped here.
# After a reboot, the PHYTEC firmware is running again.
set -euo pipefail

FIRMWARE_DIR=/home/app/firmware
FIRMWARE=demo_rpmsg.elf

if [[ $(id -u) -ne 0 ]]; then
	exec sudo "$0" "$@"
fi

if [[ ! -f $FIRMWARE_DIR/$FIRMWARE ]]; then
	echo "ERROR: $FIRMWARE_DIR/$FIRMWARE is missing! On the PC: ./run_1_deploy.sh" >&2
	exit 1
fi

# The numbering of remoteprocX is not fixed: Select the M4F by its name.
REMOTEPROC=
for r in /sys/class/remoteproc/remoteproc*; do
	if [[ $(<"$r/name") == *.m4fss ]]; then
		REMOTEPROC=$r
	fi
done
if [[ -z $REMOTEPROC ]]; then
	echo "ERROR: No remoteproc for the M4F found!" >&2
	exit 1
fi

modprobe -a rpmsg_ns rpmsg_ctrl rpmsg_char

# The python application runs as user 'app' and requires access to /dev/rpmsg*.
# In /run: The rule is gone after a reboot.
mkdir -p /run/udev/rules.d
echo 'KERNEL=="rpmsg[0-9]*|rpmsg_ctrl[0-9]*", GROUP="app", MODE="0660"' >/run/udev/rules.d/90-rpmsg.rules
udevadm control --reload

if [[ $(<"$REMOTEPROC/state") != offline ]]; then
	echo "Stop $(<"$REMOTEPROC/firmware") on $(<"$REMOTEPROC/name")"
	echo stop >"$REMOTEPROC/state"
fi

# -n: The kernel takes the path literally, including a newline
echo -n "$FIRMWARE_DIR" >/sys/module/firmware_class/parameters/path
echo "$FIRMWARE" >"$REMOTEPROC/firmware"
echo start >"$REMOTEPROC/state"

echo "Started $FIRMWARE on $(<"$REMOTEPROC/name"): $(<"$REMOTEPROC/state")"
echo "Log: sudo cat /sys/kernel/debug/remoteproc/$(basename "$REMOTEPROC")/trace0"
