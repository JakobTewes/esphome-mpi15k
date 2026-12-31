import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number
from esphome.const import ENTITY_CATEGORY_CONFIG

from .. import MPI15K_COMPONENT_SCHEMA, mpi15k_ns
from ..const import CONF_MPI15K_ID

DEPENDENCIES = ["mpi15k"]
MULTI_CONF = False

MaximumChargeCurrentNumber = mpi15k_ns.class_(
    "MaximumChargeCurrentNumber", number.Number
)
MaximumAcChargeCurrentNumber = mpi15k_ns.class_(
    "MaximumAcChargeCurrentNumber", number.Number
)
MaximumDischargeCurrentNumber = mpi15k_ns.class_(
    "MaximumDischargeCurrentNumber", number.Number
)

CONF_MAXIMUM_CHARGE_CURRENT = "maximum_charge_current"
CONF_MAXIMUM_AC_CHARGE_CURRENT = "maximum_ac_charge_current"
CONF_MAXIMUM_DISCHARGE_CURRENT = "maximum_discharge_current"

CONFIG_SCHEMA = MPI15K_COMPONENT_SCHEMA.extend(
    {
        cv.Optional(CONF_MAXIMUM_CHARGE_CURRENT): number.number_schema(
            MaximumChargeCurrentNumber,
            entity_category=ENTITY_CATEGORY_CONFIG,
            unit_of_measurement="A",
            device_class="current",
        ),
        cv.Optional(CONF_MAXIMUM_AC_CHARGE_CURRENT): number.number_schema(
            MaximumAcChargeCurrentNumber,
            entity_category=ENTITY_CATEGORY_CONFIG,
            unit_of_measurement="A",
            device_class="current",
        ),
        cv.Optional(CONF_MAXIMUM_DISCHARGE_CURRENT): number.number_schema(
            MaximumDischargeCurrentNumber,
            entity_category=ENTITY_CATEGORY_CONFIG,
            unit_of_measurement="A",
            device_class="current",
        ),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_MPI15K_ID])
    if setting := config.get(CONF_MAXIMUM_CHARGE_CURRENT):
        value = await number.new_number(setting, min_value=0, max_value=299.9, step=0.1)
        await cg.register_parented(value, parent)
        cg.add(parent.set_maximum_charge_current_number(value))
    if setting := config.get(CONF_MAXIMUM_AC_CHARGE_CURRENT):
        value = await number.new_number(setting, min_value=0, max_value=299.9, step=0.1)
        await cg.register_parented(value, parent)
        cg.add(parent.set_maximum_ac_charge_current_number(value))
    if setting := config.get(CONF_MAXIMUM_DISCHARGE_CURRENT):
        value = await number.new_number(setting, min_value=0, max_value=299, step=1)
        await cg.register_parented(value, parent)
        cg.add(parent.set_maximum_discharge_current_number(value))
