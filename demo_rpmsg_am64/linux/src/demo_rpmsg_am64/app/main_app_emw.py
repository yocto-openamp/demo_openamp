import asyncio

from demo_rpmsg_am64.lib import util_app_emw, util_cmd_to_a53


def main() -> None:
    handler_cmd_a53_console = util_cmd_to_a53.HandlerCmdA53Console()

    asyncio.run(util_app_emw.demo_rpmsg_am64(handler_cmd_a53=handler_cmd_a53_console))


if __name__ == "__main__":
    main()
