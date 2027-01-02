import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor
from esphome.const import ENTITY_CATEGORY_DIAGNOSTIC

from .. import MPI15K_COMPONENT_SCHEMA

DEPENDENCIES = ["mpi15k"]

TYPES = (
    "operating_mode",
    "battery_power_direction",
    "dc_ac_power_direction",
    "line_power_direction",
    "solar_energy_distribution_priority",
    "battery_type",
    "inverter_datetime",
    "inverter_serial_number",
    "inverter_firmware_version",
    "inverter_firmware_version_2",
    "inverter_model",
    "inverter_model_code",
)
DIAGNOSTIC_TYPES = (
    "rated_machine_type",
    "rated_topology",
    "rated_parallel_output",
)
RAW_TYPES = (
    "last_flag_response",
    "last_gs_response",
    "last_ps_response",
    "last_mod_response",
    "last_ws_response",
    "last_hecs_response",
    "last_bats_response",
    "last_et_response",
    "last_ed_response",
    "last_em_response",
    "last_ey_response",
    "last_t_response",
)

CONFIG_SCHEMA = MPI15K_COMPONENT_SCHEMA.extend(
    {
        **{cv.Optional(key): text_sensor.text_sensor_schema() for key in TYPES},
        **{
            cv.Optional(key): text_sensor.text_sensor_schema(
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC
            )
            for key in (*DIAGNOSTIC_TYPES, *RAW_TYPES)
        },
    }
)


async def to_code(config):
    parent = await cg.get_variable(config["mpi15k_id"])
    for key in (*TYPES, *DIAGNOSTIC_TYPES, *RAW_TYPES):
        if key in config:
            value = await text_sensor.new_text_sensor(config[key])
            cg.add(getattr(parent, f"set_{key}")(value))
