import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from esphome.const import (
    DEVICE_CLASS_CURRENT,
    DEVICE_CLASS_ENERGY,
    DEVICE_CLASS_POWER,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_VOLTAGE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_AMPERE,
    UNIT_CELSIUS,
    UNIT_HERTZ,
    UNIT_KILOWATT_HOURS,
    UNIT_PERCENT,
    UNIT_VOLT,
    UNIT_VOLT_AMPS,
    UNIT_WATT,
)

from .. import MPI15K_COMPONENT_SCHEMA

DEPENDENCIES = ["mpi15k"]

TYPES = {
    "pv_voltage_1": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "pv_voltage_2": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "pv_current_1": sensor.sensor_schema(
        unit_of_measurement=UNIT_AMPERE,
        accuracy_decimals=2,
        device_class=DEVICE_CLASS_CURRENT,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "pv_current_2": sensor.sensor_schema(
        unit_of_measurement=UNIT_AMPERE,
        accuracy_decimals=2,
        device_class=DEVICE_CLASS_CURRENT,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "battery_voltage": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "battery_capacity": sensor.sensor_schema(
        unit_of_measurement=UNIT_PERCENT,
        accuracy_decimals=0,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "battery_current": sensor.sensor_schema(
        unit_of_measurement=UNIT_AMPERE,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_CURRENT,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_voltage_r": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_voltage_s": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_voltage_t": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_frequency": sensor.sensor_schema(
        unit_of_measurement=UNIT_HERTZ,
        accuracy_decimals=2,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_current_r": sensor.sensor_schema(
        unit_of_measurement=UNIT_AMPERE,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_CURRENT,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_current_s": sensor.sensor_schema(
        unit_of_measurement=UNIT_AMPERE,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_CURRENT,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_current_t": sensor.sensor_schema(
        unit_of_measurement=UNIT_AMPERE,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_CURRENT,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_voltage_r": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_voltage_s": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_voltage_t": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_frequency": sensor.sensor_schema(
        unit_of_measurement=UNIT_HERTZ,
        accuracy_decimals=2,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_current_r": sensor.sensor_schema(
        unit_of_measurement=UNIT_AMPERE,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_CURRENT,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_current_s": sensor.sensor_schema(
        unit_of_measurement=UNIT_AMPERE,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_CURRENT,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_current_t": sensor.sensor_schema(
        unit_of_measurement=UNIT_AMPERE,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_CURRENT,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "internal_temperature": sensor.sensor_schema(
        unit_of_measurement=UNIT_CELSIUS,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_TEMPERATURE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "component_max_temperature": sensor.sensor_schema(
        unit_of_measurement=UNIT_CELSIUS,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_TEMPERATURE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "external_battery_temperature": sensor.sensor_schema(
        unit_of_measurement=UNIT_CELSIUS,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_TEMPERATURE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "solar_input_power_1": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "solar_input_power_2": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "battery_power": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_active_power_r": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_active_power_s": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_active_power_t": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_input_total_active_power": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_active_power_r": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_active_power_s": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_active_power_t": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_total_active_power": sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_POWER,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_apparent_power_r": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT_AMPS,
        accuracy_decimals=0,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_apparent_power_s": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT_AMPS,
        accuracy_decimals=0,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_apparent_power_t": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT_AMPS,
        accuracy_decimals=0,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_total_apparent_power": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT_AMPS,
        accuracy_decimals=0,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    "ac_output_power_percentage": sensor.sensor_schema(
        unit_of_measurement=UNIT_PERCENT,
        accuracy_decimals=0,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
}

BATS_SCALED = {
    "battery_maximum_charge_current": (UNIT_AMPERE, DEVICE_CLASS_CURRENT),
    "battery_constant_charge_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE),
    "battery_floating_charge_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE),
    "battery_stop_charger_current": (UNIT_AMPERE, DEVICE_CLASS_CURRENT),
    "battery_recover_charge_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE),
    "battery_under_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE),
    "battery_under_voltage_release": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE),
    "battery_weak_voltage_hybrid": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE),
    "battery_weak_voltage_release_hybrid": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE),
    "ac_charger_keep_battery_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE),
    "battery_temperature_compensation": ("mV", None),
    "max_ac_charging_current": (UNIT_AMPERE, DEVICE_CLASS_CURRENT),
}
for key, (unit, device_class) in BATS_SCALED.items():
    schema_options = {
        "unit_of_measurement": unit,
        "accuracy_decimals": 1,
    }
    if device_class is not None:
        schema_options["device_class"] = device_class
    TYPES[key] = sensor.sensor_schema(**schema_options)

TYPES["battery_keep_charged_minutes"] = sensor.sensor_schema(
    unit_of_measurement="min", accuracy_decimals=0
)
TYPES["battery_discharge_max_current_hybrid"] = sensor.sensor_schema(
    unit_of_measurement=UNIT_AMPERE,
    accuracy_decimals=0,
    device_class=DEVICE_CLASS_CURRENT,
)
for key in (
    "battery_under_soc",
    "battery_under_back_soc",
    "battery_weak_soc_hybrid",
    "battery_weak_back_soc_hybrid",
):
    TYPES[key] = sensor.sensor_schema(
        unit_of_measurement=UNIT_PERCENT, accuracy_decimals=0
    )
TYPES["battery_unknown_field_23"] = sensor.sensor_schema(accuracy_decimals=0)

TYPES["generated_energy_total"] = sensor.sensor_schema(
    unit_of_measurement=UNIT_KILOWATT_HOURS,
    device_class=DEVICE_CLASS_ENERGY,
    state_class=STATE_CLASS_TOTAL_INCREASING,
    accuracy_decimals=0,
)
for key in (
    "generated_energy_today",
    "generated_energy_year",
    "generated_energy_last_completed_hour",
):
    TYPES[key] = sensor.sensor_schema(
        unit_of_measurement="Wh",
        device_class=DEVICE_CLASS_ENERGY,
        state_class=STATE_CLASS_MEASUREMENT,
        accuracy_decimals=0,
    )

# EM is intentionally queried for the previous calendar month (mpp-solar
# workflow parity); it is not the inverter's current-month accumulator.
TYPES["generated_energy_month"] = sensor.sensor_schema(
    unit_of_measurement="Wh",
    icon="mdi:calendar-month",
    device_class=DEVICE_CLASS_ENERGY,
    state_class=STATE_CLASS_MEASUREMENT,
    accuracy_decimals=0,
)
TYPES["maximum_feed_in_power"] = sensor.sensor_schema(
    unit_of_measurement=UNIT_WATT,
    device_class=DEVICE_CLASS_POWER,
    state_class=STATE_CLASS_MEASUREMENT,
    accuracy_decimals=0,
)

# PIRI ratings and DI defaults are diagnostic reference values, not live settings.
REFERENCE_SENSORS = {
    "rated_ac_input_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "rated_ac_input_frequency": (UNIT_HERTZ, None, 1),
    "rated_ac_input_current": (UNIT_AMPERE, DEVICE_CLASS_CURRENT, 1),
    "rated_ac_output_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "rated_ac_output_current": (UNIT_AMPERE, DEVICE_CLASS_CURRENT, 1),
    "rated_mppt_current_per_string": (UNIT_AMPERE, DEVICE_CLASS_CURRENT, 1),
    "rated_battery_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "rated_mppt_tracker_count": (None, None, 0),
    "default_feed_ac_high_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_feed_ac_low_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_feed_ac_high_frequency": (UNIT_HERTZ, None, 2),
    "default_feed_ac_low_frequency": (UNIT_HERTZ, None, 2),
    "default_mppt_high_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_mppt_low_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_solar_high_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_solar_low_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_solar_high_average_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_lcd_sleep_seconds": ("s", None, 0),
    "default_battery_maximum_charge_current": (UNIT_AMPERE, DEVICE_CLASS_CURRENT, 1),
    "default_battery_constant_charge_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_battery_float_charge_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_feed_power_wait_seconds": ("s", None, 0),
    "default_battery_under_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_battery_under_back_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_battery_weak_voltage_hybrid": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_battery_weak_back_voltage_hybrid": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
    "default_battery_stop_charge_current": (UNIT_AMPERE, DEVICE_CLASS_CURRENT, 1),
    "default_battery_recover_charge_voltage": (UNIT_VOLT, DEVICE_CLASS_VOLTAGE, 1),
}
for key, (unit, device_class, decimals) in REFERENCE_SENSORS.items():
    options = {
        "accuracy_decimals": decimals,
        "entity_category": ENTITY_CATEGORY_DIAGNOSTIC,
    }
    if unit is not None:
        options["unit_of_measurement"] = unit
    if device_class is not None:
        options["device_class"] = device_class
    TYPES[key] = sensor.sensor_schema(**options)

CONFIG_SCHEMA = MPI15K_COMPONENT_SCHEMA.extend(
    {cv.Optional(key): schema for key, schema in TYPES.items()}
)


async def to_code(config):
    parent = await cg.get_variable(config["mpi15k_id"])
    for key in TYPES:
        if key in config:
            value = await sensor.new_sensor(config[key])
            cg.add(getattr(parent, f"set_{key}")(value))
