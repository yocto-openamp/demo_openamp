#!/usr/bin/env bash
set -euo pipefail

REPO_DIR=$(dirname "$PWD")
if [[ ! -f $REPO_DIR/PROJECT_MARKER.txt ]]; then
	echo "ERROR: Start this script from the corresponding folder!" >&2
	exit 1
fi

# PRISTINE=--pristine
PRISTINE=

time docker run --rm -it \
	--user "$(id -u):$(id -g)" \
	--volume "$REPO_DIR:$REPO_DIR" \
	ghcr.io/yocto-openamp/zephyr-dev:$(uname -m) \
	west build \
	$PRISTINE \
	--board phyboard_electra/am6442/m4 \
	--build-dir "$PWD/build" \
	"$PWD/zephyr" \
	-- \
	-DCONF_FILE=prj_phyboard_electra_m4.conf \
	-DDTC_OVERLAY_FILE=prj_phyboard_electra_m4.overlay

# ENV CCACHE_DIR=/opt/ccache
