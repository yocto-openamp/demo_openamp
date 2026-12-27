#!/usr/bin/env bash
# On the board: Start the zephyr application and the python application.
set -euo pipefail

REPO_DIR=$(dirname "$PWD")
if [[ ! -f $REPO_DIR/PROJECT_MARKER.txt ]]; then
	echo "ERROR: Start this script from the corresponding folder!" >&2
	exit 1
fi

./run_2_load_firmware.sh

exec "$REPO_DIR/demo_rpmsg_am64/.venv/bin/python" -m demo_rpmsg_am64.appweb.main_appweb_mallow
