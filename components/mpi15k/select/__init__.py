import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import select
from esphome.const import ENTITY_CATEGORY_CONFIG

from .. import MPI15K_COMPONENT_SCHEMA, mpi15k_ns
from ..const import CONF_MPI15K_ID

DEPENDENCIES = ["mpi15k"]
MULTI_CONF = False

SolarEnergyDistributionPrioritySelect = mpi15k_ns.class_(
    "SolarEnergyDistributionPrioritySelect", select.Select
)

CONF_SOLAR_ENERGY_DISTRIBUTION_PRIORITY = "solar_energy_distribution_priority"
OPTIONS = ["Battery-Load-Grid", "Load-Battery-Grid", "Load-Grid-Battery"]

CONFIG_SCHEMA = MPI15K_COMPONENT_SCHEMA.extend(
    {
        cv.Optional(CONF_SOLAR_ENERGY_DISTRIBUTION_PRIORITY): select.select_schema(
            SolarEnergyDistributionPrioritySelect,
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_MPI15K_ID])
    if setting := config.get(CONF_SOLAR_ENERGY_DISTRIBUTION_PRIORITY):
        value = await select.new_select(setting, options=OPTIONS)
        await cg.register_parented(value, parent)
        cg.add(parent.set_solar_energy_distribution_priority_select(value))
