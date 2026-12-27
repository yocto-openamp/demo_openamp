from demo_openamp.openamp.util_rpmsg import Rpmsg

from demo_rpmsg_am64.lib import util_cmd_to_a53, util_constants


async def demo_rpmsg_am64(handler_cmd_a53: util_cmd_to_a53.HandlerCmdA53) -> None:
    """
    The EMW application just handling the rpmsg messages.
    Without GUI, observer, etc!
    """
    async with Rpmsg(
        channel_name=util_constants.CHANNEL_NAME_CMD,
        control_name=None,
        timeout=10.0,
    ) as rpmsg_cmd:
        # The status shares this channel, so finish the ping-pong first.
        await util_cmd_to_a53.init_cmd(rpmsg_cmd=rpmsg_cmd)
        await util_cmd_to_a53.handle_cmd_pingpong(rpmsg_cmd=rpmsg_cmd)
        await handler_cmd_a53.handle_msg_to_A53(rpmsg_cmd=rpmsg_cmd)
