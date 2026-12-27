import pathlib

DIRECTORY_OF_THIS_FILE = pathlib.Path(__file__).parent
DIRECTORY_DATA = DIRECTORY_OF_THIS_FILE.parent.parent.parent.parent / "data"
DIRECTORY_DATA.mkdir(exist_ok=True)


PREFIX_M7 = "/m7"
PREFIX_A53 = "/a53"

NEXUS_PORT = 8001


# This must match the endpoint name in main.cpp.
CHANNEL_NAME_CMD: str = "rpmsg-emw-CMD"
