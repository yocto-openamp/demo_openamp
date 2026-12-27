import typing

import pydantic
from experiment_datadefinitions.utils.util_pydantic import SchemaExtra


class ModelM7StatusChannel(pydantic.BaseModel):
    cpp_filename: typing.ClassVar[str] = "m7_status_channel"
    """
    Used to name the generated files, e.g. generated_m7_status_channel_struct.hpp
    """

    model_config = pydantic.ConfigDict(validate_assignment=True)

    tx_ok: int = pydantic.Field(
        default=0,
        json_schema_extra=SchemaExtra(
            unit="1",
            comment="Transmit ok count",
        ).dict,
    )

    tx_err: int = pydantic.Field(
        default=0,
        json_schema_extra=SchemaExtra(
            unit="1",
            comment="Transmit error count",
        ).dict,
    )

    tx_last_err: int = pydantic.Field(
        default=0,
        json_schema_extra=SchemaExtra(
            unit="1",
            comment="Last Transmit Error Code (absolute value)",
        ).dict,
    )
    rx_ok: int = pydantic.Field(
        default=0,
        json_schema_extra=SchemaExtra(
            unit="1",
            comment="Receive ok count",
        ).dict,
    )


class ModelM7StatusZephyr(pydantic.BaseModel):
    cpp_filename: typing.ClassVar[str] = "m7_status_zephyr"

    mailbox_notify_err: int = pydantic.Field(
        default=0,
        json_schema_extra=SchemaExtra(
            comment="Mailbox Notify Error Count. Excluding -EBUSY: See mailbox_notify_coalesced",
        ).dict,
    )

    mailbox_notify_coalesced: int = pydantic.Field(
        default=0,
        json_schema_extra=SchemaExtra(
            comment="Mailbox Notify -EBUSY Count: The previous notify is still pending",
        ).dict,
    )

    mailbox_last_error_code: int = pydantic.Field(
        default=0,
        json_schema_extra=SchemaExtra(
            comment="Last Mailbox Notify Error Code (absolute value). Excluding -EBUSY",
        ).dict,
    )


class ModelM7Status(pydantic.BaseModel):
    cpp_filename: typing.ClassVar[str] = "m7_status"
    """
    Used to name the generated files, e.g. generated_m7_status_struct.hpp
    """

    model_config = pydantic.ConfigDict(validate_assignment=True)

    git_commit: str = pydantic.Field(
        default="",
        json_schema_extra=SchemaExtra(
            comment="The git commit of the firmware source",
            cpp_string_len=64,
        ).dict,
    )

    status_zephyr: ModelM7StatusZephyr = pydantic.Field(
        default_factory=lambda: ModelM7StatusZephyr(),
    )

    channel_cmd: ModelM7StatusChannel = pydantic.Field(
        default_factory=lambda: ModelM7StatusChannel(),
    )


class ModelIrqX19_7(pydantic.BaseModel):
    """
    The message sent by the IRQ Throttler on the M7.
    See lib_irq_throttler_AGENT.md.
    """

    cpp_filename: typing.ClassVar[str] = "irq_x19_7"
    """
    Used to name the generated files, e.g. generated_irq_x19_7_struct.hpp
    """

    model_config = pydantic.ConfigDict(validate_assignment=True)

    irq_timestamp_us: int = pydantic.Field(
        default=0,
        json_schema_extra=SchemaExtra(
            unit="us",
            comment="The timestamp at which the interrupt occurred",
            cpp_type="uint64_t",
        ).dict,
    )
    irq_counter: int = pydantic.Field(
        default=0,
        json_schema_extra=SchemaExtra(
            unit="1",
            comment="A counter incremented for each interrupt. It may wrap on overflow",
            cpp_type="uint16_t",
        ).dict,
    )
    irq_dropped_counter: int = pydantic.Field(
        default=0,
        json_schema_extra=SchemaExtra(
            unit="1",
            comment=(
                "A counter incremented for each interrupt whose message is dropped "
                "by the rate limit. It may wrap on overflow"
            ),
            cpp_type="uint16_t",
        ).dict,
    )
    is_interrupt: bool = pydantic.Field(
        default=False,
        json_schema_extra=SchemaExtra(
            comment="true for an interrupt message and false for a livesign",
        ).dict,
    )


class ModelCommon(pydantic.BaseModel):
    model_config = pydantic.ConfigDict(validate_assignment=True)

    started: int = pydantic.Field(
        default=0,
        ge=0,
        le=1,
        json_schema_extra=SchemaExtra(
            comment="0: off, 1: started",
        ).dict,
    )

    debuglevel: int = pydantic.Field(
        default=3,
        ge=0,
        le=4,
        json_schema_extra=SchemaExtra(
            comment="0: off, 1: debug, 2: info, 3: warn, 4: error",
        ).dict,
    )


class ModelM7(pydantic.BaseModel):
    model_config = pydantic.ConfigDict(validate_assignment=True)

    status: ModelM7Status = pydantic.Field(
        default_factory=lambda: ModelM7Status(),
    )
    irk_X19_7: ModelIrqX19_7 = pydantic.Field(
        default_factory=lambda: ModelIrqX19_7(),
    )


class ModelA53(pydantic.BaseModel):
    model_config = pydantic.ConfigDict(validate_assignment=True)

    common: ModelCommon = pydantic.Field(
        default_factory=lambda: ModelCommon(),
    )


class ModelEMW(pydantic.BaseModel):
    model_config = pydantic.ConfigDict(validate_assignment=True)

    # Same as util_constants.PREFIX_A53
    a53: ModelA53 = pydantic.Field(
        default_factory=lambda: ModelA53(),
    )

    # Same as util_constants.PREFIX_M7
    m7: ModelM7 = pydantic.Field(
        default_factory=lambda: ModelM7(),
    )
