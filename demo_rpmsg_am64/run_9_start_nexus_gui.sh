set -x

REPO_DIR=$(dirname "$PWD")
if [[ ! -f $REPO_DIR/PROJECT_MARKER.txt ]]; then
	echo "ERROR: Start this script from the corresponding folder!" >&2
	exit 1
fi

$REPO_DIR/demo_rpmsg_am64/.venv/bin/python -m demo_rpmsg_am64.appweb.main_appweb_nexus
