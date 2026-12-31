import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import button
from esphome.const import ENTITY_CATEGORY_CONFIG

from .. import MPI15K_COMPONENT_SCHEMA, mpi15k_ns
from ..const import CONF_MPI15K_ID

DEPENDENCIES = ["mpi15k"]
MULTI_CONF = False

SyncTimeButton = mpi15k_ns.class_("SyncTimeButton", button.Button)

CONFIG_SCHEMA = MPI15K_COMPONENT_SCHEMA.extend(
    {
        cv.Required("sync_time"): button.button_schema(
            SyncTimeButton, entity_category=ENTITY_CATEGORY_CONFIG
        ),
    }
)


async def to_code(config):
    value = await button.new_button(config["sync_time"])
    await cg.register_parented(value, config[CONF_MPI15K_ID])
