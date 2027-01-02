# ESPHome MPI 15KW (PI17m058)

ESPHome external component for MPP Solar MPI 15KW inverters speaking the
PI17m058 UART protocol. It is independent of ESPHome forks and is intended for
an ESP32 connected through an appropriate **RS232-to-3.3 V TTL** level shifter.
Never connect an inverter RS232 signal directly to an ESP32 UART pin.

The component provides read-only live telemetry, settings/energy readback,
manual time synchronization, and a deliberately small set of manual writable
controls. It is not a generic implementation of every PI17 command.

## Safety and release policy

- Inverter setters are sent only after an explicit Home Assistant action; this
  component does not schedule or automate setting changes.
- An inverter ACK confirms only that the command frame was accepted. Writable
  entities do **not** publish a requested value optimistically; BATS or HECS
  readback is authoritative. NAK or timeout retains the last verified value.
- Treat protocol-wide limits as encoding limits, **not** safe installation
  limits. Check the inverter/battery documentation and use small reversible
  changes with an independent readback.
- Raw-frame text sensors are diagnostics. Keep them disabled in production.
- Where two inverter configurations form an active/cold-standby pair, release
  and pin both to the same tested component revision. OTA only the explicitly
  selected, powered device.

The latest local acceptance baseline is ESPHome Stable **2026.12.3**. The
validation script deliberately rejects an installed ESPHome version once a newer
published stable release exists.

## Installation

The ESPHome manager must be able to fetch the Git URL. Keep private Git
credentials outside YAML (for example, ESPHome `secrets.yaml`) and never commit
them.

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/JakobTewes/esphome-mpi15k.git
      # Production: pin an approved release tag.
      ref: v1.1.0
    components: [mpi15k]
```

For development, `ref: main` is appropriate. Before a production flash, pin an
immutable tested commit or release tag in **every** paired inverter YAML.

Start from [`examples/esp32-mpi15k.yaml`](examples/esp32-mpi15k.yaml). It has no
credentials and includes ESP32/ESP-IDF, 2400-baud UART, SNTP, a safe telemetry
profile, and opt-in manual controls.

### Minimal configuration

```yaml
uart:
  id: inverter_uart
  baud_rate: 2400
  tx_pin: GPIO17
  rx_pin: GPIO16

time:
  - platform: sntp
    id: inverter_time
    timezone: Europe/Vienna

mpi15k:
  id: inverter
  uart_id: inverter_uart
  time_id: inverter_time
```

`time_id` is required for calendar energy queries and the manual DAT button.
Set `logger.baud_rate: 0` when UART0 would otherwise share the inverter line.
GPIO assignment, grounding, and the level converter are hardware-specific.

## Hardware, RJ45 connection, and power

The inverter communication port may use an **RJ45 connector**, but it is not an
Ethernet port. On the installation used to validate this component, one custom
RJ45 harness carries the inverter UART connection and a supply from the
inverter port to the ESP32 interface. This makes the ESP installation
self-powered by the inverter: it needs no separate USB or wall power supply
while the inverter port is energized.

This is an installation pattern, **not a universal MPI 15KW pinout or power
specification**. Connector wiring, available supply voltage/current, grounding,
and signal levels can differ by inverter revision and accessory. Before copying
it, consult the documentation for the exact inverter and measure the port with
a multimeter.

- Use a correctly designed harness, with strain relief and insulation; do not
  treat the RJ45 socket as Ethernet or connect it to network equipment.
- Feed the ESP32 only through a regulator/converter that accepts the measured
  port supply and supplies the board's required voltage/current. Never assume
  that the port is 3.3 V or 5 V.
- Keep RS232 conversion separate from power regulation. The UART still requires
  an appropriate **RS232-to-3.3 V TTL** level shifter; never wire an inverter
  RS232 signal directly to an ESP32 pin.
- Confirm ground/reference requirements for the particular interface and test
  telemetry before enabling a writable entity.
- A self-powered ESP remains dependent on the inverter being powered. Home
  Assistant and Wi-Fi/network availability are separate requirements.

If you have a confirmed pinout or a different safe wiring arrangement, please
open a documentation contribution with the inverter model/revision and no
private site details.

## Polling and response handling

| Command group | Commands | Default interval | Notes |
|---|---|---:|---|
| Live | GS, PS, MOD, WS | 10 s | Telemetry, operating mode, warnings |
| Configuration | BATS, HECS, T, ID, VFW, VFW2, MD, DM, GPMP | 15 min | Settings, identity, feed-in capability, and inverter time; also refreshed after successful setters |
| Energy | ET, ED, EM, EY, EH | 5 min | ED is current day; EM is the preceding completed calendar month; EH is the preceding completed local hour |

A response timeout is 5 seconds. Valid responses set the PI17 communication
binary sensor on; it becomes unavailable after 60 seconds without a valid
response. A query NAK disables only that query until restart. Setter NAK/timeouts
do not disable future manual attempts.

PI17 firmware observed in the field emits a one-byte-defective CRC for a valid
HECS response. The component accepts this exception only for a structurally
valid HECS payload; normal CRC validation remains required for every other
response.

## Entities and protocol coverage

All platform keys are optional. Configuring an entity enables only its required
PI17 polling command.

### Numeric sensors

| Group | YAML keys | Source / units |
|---|---|---|
| PV/battery live | `pv_voltage_1`, `pv_voltage_2`, `pv_current_1`, `pv_current_2`, `battery_voltage`, `battery_capacity`, `battery_current` | GS; V, A, %, as applicable |
| AC live | `ac_input_voltage_r/s/t`, `ac_input_frequency`, `ac_input_current_r/s/t`, `ac_output_voltage_r/s/t`, `ac_output_frequency`, `ac_output_current_r/s/t` | GS; V, Hz, A |
| Temperatures | `internal_temperature`, `component_max_temperature`, `external_battery_temperature` | GS; °C |
| Power | `solar_input_power_1`, `solar_input_power_2`, `battery_power`, `ac_input_active_power_r/s/t`, `ac_input_total_active_power`, `ac_output_active_power_r/s/t`, `ac_output_total_active_power`, `ac_output_apparent_power_r/s/t`, `ac_output_total_apparent_power`, `ac_output_power_percentage` | PS; W, VA, % |
| Battery settings | `battery_maximum_charge_current`, `battery_constant_charge_voltage`, `battery_floating_charge_voltage`, `battery_stop_charger_current`, `battery_keep_charged_minutes`, `battery_recover_charge_voltage`, `battery_under_voltage`, `battery_under_voltage_release`, `battery_weak_voltage_hybrid`, `battery_weak_voltage_release_hybrid`, `ac_charger_keep_battery_voltage`, `battery_temperature_compensation`, `max_ac_charging_current`, `battery_discharge_max_current_hybrid`, `battery_under_soc`, `battery_under_back_soc`, `battery_weak_soc_hybrid`, `battery_weak_back_soc`, `battery_unknown_field_23` | BATS; A, V, minutes, %, or device-specific field |
| Energy | `generated_energy_total`, `generated_energy_today`, `generated_energy_month`, `generated_energy_year`, `generated_energy_last_completed_hour` | ET/ED/EM/EY/EH; Wh |
| Feed-in capability | `maximum_feed_in_power` | GPMP; W |

`generated_energy_year` is retained as a diagnostic value. Do not use it for
critical automation until it agrees with the inverter firmware/display for the
particular installation.

### Binary and text sensors

| Platform | Keys | Source |
|---|---|---|
| `binary_sensor` | `communication`, `setting_changed`, `ac_output_connected`, `solar_input_1_working`, `solar_input_2_working` | communication state, GS or PS |
| `binary_sensor` | `warning_solar_input_1_loss`, `warning_solar_input_2_loss`, `warning_solar_input_1_voltage_high`, `warning_solar_input_2_voltage_high`, `warning_battery_under_voltage`, `warning_battery_low_voltage`, `warning_battery_disconnected`, `warning_battery_over_voltage`, `warning_battery_low_hybrid`, `warning_grid_voltage_high_loss`, `warning_grid_voltage_low_loss`, `warning_grid_frequency_high_loss`, `warning_grid_frequency_low_loss`, `warning_ac_input_average_voltage_over`, `warning_ac_input_voltage_loss`, `warning_ac_input_frequency_loss`, `warning_ac_input_island`, `warning_ac_input_phase_dislocation`, `warning_over_temperature`, `warning_overload`, `warning_emergency_power_off`, `warning_ac_input_wave_loss` | WS |
| `binary_sensor` | `ac_charger_keep_battery_voltage_enabled` | BATS |
| `binary_sensor` | `solar_charge_battery_enabled`, `ac_charge_battery_enabled`, `feed_power_to_utility_enabled`, `battery_discharge_to_loads_solar_normal_enabled`, `battery_discharge_to_loads_solar_loss_enabled`, `battery_discharge_to_grid_solar_normal_enabled`, `battery_discharge_to_grid_solar_loss_enabled` | HECS |
| `text_sensor` | `operating_mode`, `battery_power_direction`, `dc_ac_power_direction`, `line_power_direction` | MOD or PS |
| `text_sensor` | `solar_energy_distribution_priority`, `battery_type`, `inverter_datetime` | HECS, BATS, T |
| `text_sensor` | `inverter_serial_number`, `inverter_firmware_version`, `inverter_firmware_version_2`, `inverter_model`, `inverter_model_code` | ID, VFW, VFW2, MD, DM |

Optional diagnostic text-sensor keys are `last_gs_response`, `last_ps_response`,
`last_mod_response`, `last_ws_response`, `last_hecs_response`,
`last_bats_response`, `last_et_response`, `last_ed_response`,
`last_em_response`, `last_ey_response`, `last_t_response`, and
`last_flag_response`. FLAG is exposed only as an opt-in raw diagnostic response;
its 21 fields are not assigned names. This entity is fixture-tested but has not
been verified on hardware. Raw responses should not be enabled in normal profiles.

### Rated information and default values

PIRI and DI are optional read-only diagnostic entities, polled at the
configuration interval only when configured. Mappings follow the PI17 reference
and captured MPI 15KW PI17m058 payloads; other firmware variants may differ.
DI values are **defaults**, not active settings; do not use them as BATS/HECS
readback. Unknown PIRI extensions and ambiguous DI fields are not exposed.

| Source | Sensor keys |
|---|---|
| PIRI | `rated_ac_input_voltage`, `rated_ac_input_frequency`, `rated_ac_input_current`, `rated_ac_output_voltage`, `rated_ac_output_current`, `rated_mppt_current_per_string`, `rated_battery_voltage`, `rated_mppt_tracker_count` |
| PIRI text | `rated_machine_type`, `rated_topology`, `rated_parallel_output` |
| DI | `default_feed_ac_high_voltage`, `default_feed_ac_low_voltage`, `default_feed_ac_high_frequency`, `default_feed_ac_low_frequency`, `default_mppt_high_voltage`, `default_mppt_low_voltage`, `default_solar_high_voltage`, `default_solar_low_voltage`, `default_solar_high_average_voltage`, `default_lcd_sleep_seconds`, `default_feed_power_wait_seconds` |
| DI | `default_battery_maximum_charge_current`, `default_battery_constant_charge_voltage`, `default_battery_float_charge_voltage`, `default_battery_under_voltage`, `default_battery_under_back_voltage`, `default_battery_weak_voltage_hybrid`, `default_battery_weak_back_voltage_hybrid`, `default_battery_stop_charge_current`, `default_battery_recover_charge_voltage` |

`EMINFO` was not captured, so it is not exposed. `INGS` and `BMS` remain
excluded.

## Manual controls

```yaml
number:
  - platform: mpi15k
    mpi15k_id: inverter
    maximum_charge_current:
      name: Maximum battery charge current
    maximum_ac_charge_current:
      name: Maximum AC charge current
    maximum_discharge_current:
      name: Maximum battery discharge current

select:
  - platform: mpi15k
    mpi15k_id: inverter
    solar_energy_distribution_priority:
      name: Solar energy distribution priority

switch:
  - platform: mpi15k
    mpi15k_id: inverter
    ac_charge_battery_enabled:
      name: Charge battery from grid

button:
  - platform: mpi15k
    mpi15k_id: inverter
    sync_time:
      name: Synchronize inverter time
```

| Entity | PI17 setter | Range/options | Reconciliation |
|---|---|---|---|
| `maximum_charge_current` | MCHGC | 0.0–299.9 A, 0.1 A | BATS |
| `maximum_ac_charge_current` | MUCHGC | 0.0–299.9 A, 0.1 A | BATS |
| `maximum_discharge_current` | BDCM | 0–299 A, whole A | BATS; four-digit field (`BDCM0175`) |
| `solar_energy_distribution_priority` | SEP | `Battery-Load-Grid`, `Load-Battery-Grid`, `Load-Grid-Battery` | HECS |
| `ac_charge_battery_enabled` | EDB | explicit on/off switch for AC/grid battery charging | HECS |
| `sync_time` | DAT | configured ESPHome time | ACK only; query T separately for confirmation |

An ACK proves only that the inverter accepted the command frame; it does not
change a writable entity optimistically. PI17 firmware can apply a setting
asynchronously. The component uses a device-verified 1-second delay before a
HECS readback for energy-routing controls and the `ac_charge_battery_enabled`
switch, while BATS-backed current limits use a conservative 60-second delay.
That authoritative readback is the final setting confirmation and publishes the
actual inverter value.

`ac_charge_battery_enabled` can enable battery charging from AC/grid. It is an
explicit manual switch only: do not attach automations, verify the configured
`maximum_ac_charge_current` first, and test any change with independent HECS
readback. Disabling it (`OFF`) is the recommended normal state unless grid
charging is intentionally required.

## Validation and release process

Run the local Stable gate with a current published ESPHome installation:

```sh
ESPHOME_BIN=/path/to/venv/bin/esphome ./scripts/validate-stable.sh
python -m pytest -q
python -m ruff check .
python -m ruff format --check .
```

The GitHub Actions workflow runs these checks on pushes, pull requests, weekly,
and manually. It resolves the then-current ESPHome Stable release, validates and
compiles the minimal/full ESP32 IDF configurations, and runs the C++ host tests.

Before publishing a production tag:

1. Validate against the latest published ESPHome Stable.
2. Pin the candidate tag/commit in both active and standby YAMLs and compile both.
3. OTA only the selected powered inverter; check API availability and PI17
   communication.
4. Verify live telemetry and each new read-only entity against the inverter.
5. For any newly enabled manual control, use a safe reversible delta, wait for
   ACK, verify independent BATS/HECS readback, and restore the initial setting.
6. Flash the standby only when it is safe to power it; do not change its inverter
   settings merely to test the firmware.

The legacy `pipsolar` configuration is not migrated automatically. Its history
is not a firmware rollback mechanism: a YAML revert does not recreate a prior
binary.

## Contributing and support

Everyone is welcome to contribute: compatibility reports, documentation,
sanitized fixtures, tests, reviews, and code are all valuable. See
[CONTRIBUTING.md](CONTRIBUTING.md) for development and test guidance,
[CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) for community expectations, and
[SECURITY.md](SECURITY.md) for responsible disclosure. For compatibility
reports, include inverter model, firmware versions, ESPHome version, the YAML
entity key, and a sanitized raw frame only when requested.

## References

- [`mpp-solar` PI17 protocol](https://github.com/jblance/mpp-solar/blob/master/mppsolar/protocols/pi17.py)
- [Captured, sanitized PI17 read-only fixtures](tests/fixtures/pi17m058-readonly-device-fixtures.md)
