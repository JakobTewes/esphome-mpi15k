import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import switch

from .. import MPI15K_COMPONENT_SCHEMA, mpi15k_ns
from ..const import CONF_MPI15K_ID

DEPENDENCIES = ["mpi15k"]

AcChargeBatteryEnabledSwitch = mpi15k_ns.class_(
    "AcChargeBatteryEnabledSwitch", switch.Switch
)

CONF_AC_CHARGE_BATTERY_ENABLED = "ac_charge_battery_enabled"

CONFIG_SCHEMA = MPI15K_COMPONENT_SCHEMA.extend(
    {
        cv.Optional(CONF_AC_CHARGE_BATTERY_ENABLED): switch.switch_schema(
            AcChargeBatteryEnabledSwitch
        ),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_MPI15K_ID])
    if setting := config.get(CONF_AC_CHARGE_BATTERY_ENABLED):
        value = await switch.new_switch(setting)
        await cg.register_parented(value, config[CONF_MPI15K_ID])
        cg.add(parent.set_ac_charge_battery_enabled_switch(value))
