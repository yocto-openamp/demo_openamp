#!/usr/bin/env bash
# On the board: Start the zephyr application and the python application.
set -euo pipefail

REPO_DIR=$(dirname "$PWD")
if [[ ! -f $REPO_DIR/PROJECT_MARKER.txt ]]; then
	echo "ERROR: Start this script from the corresponding folder!" >&2
	exit 1
fi

./run_2_load_firmware.sh

# sudo: /dev/rpmsg* is only accessible by root
exec sudo "$REPO_DIR/app_emw/.venv/bin/python" -m app_emw.appweb.main_appweb_mallow
