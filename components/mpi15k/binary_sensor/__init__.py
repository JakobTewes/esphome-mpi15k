import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor
from esphome.const import ENTITY_CATEGORY_DIAGNOSTIC

from .. import MPI15K_COMPONENT_SCHEMA

DEPENDENCIES = ["mpi15k"]

TYPES = (
    "setting_changed",
    "ac_output_connected",
    "solar_input_1_working",
    "solar_input_2_working",
    "warning_solar_input_1_loss",
    "warning_solar_input_2_loss",
    "warning_solar_input_1_voltage_high",
    "warning_solar_input_2_voltage_high",
    "warning_battery_under_voltage",
    "warning_battery_low_voltage",
    "warning_battery_disconnected",
    "warning_battery_over_voltage",
    "warning_battery_low_hybrid",
    "warning_grid_voltage_high_loss",
    "warning_grid_voltage_low_loss",
    "warning_grid_frequency_high_loss",
    "warning_grid_frequency_low_loss",
    "warning_ac_input_average_voltage_over",
    "warning_ac_input_voltage_loss",
    "warning_ac_input_frequency_loss",
    "warning_ac_input_island",
    "warning_ac_input_phase_dislocation",
    "warning_over_temperature",
    "warning_overload",
    "warning_emergency_power_off",
    "warning_ac_input_wave_loss",
    "ac_charger_keep_battery_voltage_enabled",
    "solar_charge_battery_enabled",
    "ac_charge_battery_enabled",
    "feed_power_to_utility_enabled",
    "battery_discharge_to_loads_solar_normal_enabled",
    "battery_discharge_to_loads_solar_loss_enabled",
    "battery_discharge_to_grid_solar_normal_enabled",
    "battery_discharge_to_grid_solar_loss_enabled",
)

CONFIG_SCHEMA = MPI15K_COMPONENT_SCHEMA.extend(
    {
        **{cv.Optional(key): binary_sensor.binary_sensor_schema() for key in TYPES},
        cv.Optional("communication"): binary_sensor.binary_sensor_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC
        ),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config["mpi15k_id"])
    for key in (*TYPES, "communication"):
        if key in config:
            value = await binary_sensor.new_binary_sensor(config[key])
            cg.add(getattr(parent, f"set_{key}")(value))
