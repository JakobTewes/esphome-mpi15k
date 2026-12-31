import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import time, uart
from esphome.const import CONF_ID
from esphome.types import ConfigType

from .const import (
    CONF_CONFIGURATION_UPDATE_INTERVAL,
    CONF_ENERGY_UPDATE_INTERVAL,
    CONF_LIVE_UPDATE_INTERVAL,
    CONF_MPI15K_ID,
    CONF_TIME_ID,
    DEFAULT_CONFIGURATION_UPDATE_INTERVAL,
    DEFAULT_ENERGY_UPDATE_INTERVAL,
    DEFAULT_LIVE_UPDATE_INTERVAL,
)

AUTO_LOAD = [
    "binary_sensor",
    "button",
    "number",
    "select",
    "sensor",
    "switch",
    "text_sensor",
]
DEPENDENCIES = ["time", "uart"]
DOMAIN = "mpi15k"
MULTI_CONF = True

mpi15k_ns = cg.esphome_ns.namespace("mpi15k")
Mpi15k = mpi15k_ns.class_("Mpi15k", cg.Component, uart.UARTDevice)
MPI15K_COMPONENT_SCHEMA = cv.Schema({cv.Required(CONF_MPI15K_ID): cv.use_id(Mpi15k)})

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(Mpi15k),
            cv.Required(CONF_TIME_ID): cv.use_id(time.RealTimeClock),
            cv.Optional(
                CONF_LIVE_UPDATE_INTERVAL, default=DEFAULT_LIVE_UPDATE_INTERVAL
            ): cv.positive_time_period,
            cv.Optional(
                CONF_CONFIGURATION_UPDATE_INTERVAL,
                default=DEFAULT_CONFIGURATION_UPDATE_INTERVAL,
            ): cv.positive_time_period,
            cv.Optional(
                CONF_ENERGY_UPDATE_INTERVAL, default=DEFAULT_ENERGY_UPDATE_INTERVAL
            ): cv.positive_time_period,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA)
)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "mpi15k", baud_rate=2400, require_tx=True, require_rx=True
)


async def to_code(config: ConfigType) -> None:
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    time_source = await cg.get_variable(config[CONF_TIME_ID])
    cg.add(var.set_time_source(time_source))
    cg.add(
        var.set_live_update_interval(
            config[CONF_LIVE_UPDATE_INTERVAL].total_milliseconds
        )
    )
    cg.add(
        var.set_configuration_update_interval(
            config[CONF_CONFIGURATION_UPDATE_INTERVAL].total_milliseconds
        )
    )
    cg.add(
        var.set_energy_update_interval(
            config[CONF_ENERGY_UPDATE_INTERVAL].total_milliseconds
        )
    )
