import pathlib

DIRECTORY_OF_THIS_FILE = pathlib.Path(__file__).parent
DIRECTORY_DATA = DIRECTORY_OF_THIS_FILE.parent.parent.parent.parent / "data"
DIRECTORY_DATA.mkdir(exist_ok=True)


PREFIX_M7 = "/m7"
PREFIX_A53 = "/a53"

NEXUS_PORT = 8001


# These must match the endpoint names in main.cpp.
CHANNEL_NAME_CMD: str = "rpmsg-emw-CMD"
CHANNEL_NAME_IMU: str = "rpmsg-emw-IMU"
