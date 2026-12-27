#!/usr/bin/env bash
# On the PC: Copy the zephyr application to the board.
#
# Usage:
#   ./run_1_deploy.sh
#   BOARD=app@192.168.1.225 ./run_1_deploy.sh
set -euo pipefail

BOARD="${BOARD:-app@am64xx.local}"

REPO_DIR=$(dirname "$PWD")
if [[ ! -f $REPO_DIR/PROJECT_MARKER.txt ]]; then
	echo "ERROR: Start this script from the corresponding folder!" >&2
	exit 1
fi

ssh "$BOARD" mkdir -p /home/app/firmware
scp ./build/zephyr/demo_rpmsg.elf "$BOARD:/home/app/firmware/"
