#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/number/number.h"
#include "esphome/components/select/select.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/time/real_time_clock.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"

namespace esphome::mpi15k {

enum class CommandId : uint8_t {
  CMD_PI,
  CMD_GS,
  CMD_PS,
  CMD_MOD,
  CMD_WS,
  CMD_HECS,
  CMD_BATS,
  CMD_ET,
  CMD_ED,
  CMD_EM,
  CMD_EY,
  CMD_EH,
  CMD_T,
  CMD_ID,
  CMD_VFW,
  CMD_VFW2,
  CMD_MD,
  CMD_DM,
  CMD_GPMP,
  CMD_PIRI,
  CMD_DI,
  CMD_FLAG,
  CMD_DAT,
  CMD_MCHGC,
  CMD_MUCHGC,
  CMD_BDCM,
  CMD_SEP,
  CMD_EDB,
  CMD_COUNT
};
enum class CommandGroup : uint8_t { LIVE, CONFIGURATION, ENERGY, MANUAL };
enum class ResponseType : uint8_t { DATA, ACK, NAK, INVALID };

struct CommandState {
  bool enabled{false};
  bool pending{false};
  bool nak_disabled{false};
  uint32_t last_success{0};
  uint32_t last_attempt{0};
  bool attempted{false};
};

#define MPI15K_SENSOR(name, command)                                           \
protected:                                                                     \
  sensor::Sensor *name##_{nullptr};                                            \
                                                                               \
public:                                                                        \
  void set_##name(sensor::Sensor *value) {                                     \
    this->name##_ = value;                                                     \
    this->enable_command(CommandId::CMD_##command);                            \
  }
#define MPI15K_BINARY_SENSOR(name, command)                                    \
protected:                                                                     \
  binary_sensor::BinarySensor *name##_{nullptr};                               \
                                                                               \
public:                                                                        \
  void set_##name(binary_sensor::BinarySensor *value) {                        \
    this->name##_ = value;                                                     \
    this->enable_command(CommandId::CMD_##command);                            \
  }
#define MPI15K_TEXT_SENSOR(name, command)                                      \
protected:                                                                     \
  text_sensor::TextSensor *name##_{nullptr};                                   \
                                                                               \
public:                                                                        \
  void set_##name(text_sensor::TextSensor *value) {                            \
    this->name##_ = value;                                                     \
    this->enable_command(CommandId::CMD_##command);                            \
  }

class Mpi15k : public Component, public uart::UARTDevice {
public:
  void set_time_source(time::RealTimeClock *time_source) {
    this->time_source_ = time_source;
  }
  void set_live_update_interval(uint32_t interval) {
    this->live_update_interval_ = interval;
  }
  void set_configuration_update_interval(uint32_t interval) {
    this->configuration_update_interval_ = interval;
  }
  void set_energy_update_interval(uint32_t interval) {
    this->energy_update_interval_ = interval;
  }
  void setup() override;
  void loop() override;
  void dump_config() override;
  void enable_command(CommandId command);
  bool queue_time_sync();
  bool queue_maximum_charge_current(float amperes);
  bool queue_maximum_ac_charge_current(float amperes);
  bool queue_maximum_discharge_current(float amperes);
  bool queue_solar_energy_distribution_priority(const std::string &priority);
  bool queue_ac_charge_battery_enabled(bool enabled);
  void set_maximum_charge_current_number(number::Number *value) {
    this->maximum_charge_current_number_ = value;
    this->enable_command(CommandId::CMD_BATS);
  }
  void set_maximum_ac_charge_current_number(number::Number *value) {
    this->maximum_ac_charge_current_number_ = value;
    this->enable_command(CommandId::CMD_BATS);
  }
  void set_maximum_discharge_current_number(number::Number *value) {
    this->maximum_discharge_current_number_ = value;
    this->enable_command(CommandId::CMD_BATS);
  }
  void set_solar_energy_distribution_priority_select(select::Select *value) {
    this->solar_energy_distribution_priority_select_ = value;
    this->enable_command(CommandId::CMD_HECS);
  }
  void set_ac_charge_battery_enabled_switch(switch_::Switch *value) {
    this->ac_charge_battery_enabled_switch_ = value;
    this->enable_command(CommandId::CMD_HECS);
  }
  static std::string make_query_frame(const std::string &command);
  static std::string make_energy_frame(const std::string &command);
  static std::string make_setter_frame(const std::string &command);
  static uint16_t crc_xmodem(const uint8_t *data, size_t length);
  static bool validate_response_crc(const std::string &frame);
  static ResponseType classify_response(const std::string &frame);

  MPI15K_SENSOR(pv_voltage_1, GS)
  MPI15K_SENSOR(pv_voltage_2, GS)
  MPI15K_SENSOR(pv_current_1, GS)
  MPI15K_SENSOR(pv_current_2, GS)
  MPI15K_SENSOR(battery_voltage, GS)
  MPI15K_SENSOR(battery_capacity, GS)
  MPI15K_SENSOR(battery_current, GS)
  MPI15K_SENSOR(ac_input_voltage_r, GS)
  MPI15K_SENSOR(ac_input_voltage_s, GS)
  MPI15K_SENSOR(ac_input_voltage_t, GS)
  MPI15K_SENSOR(ac_input_frequency, GS)
  MPI15K_SENSOR(ac_input_current_r, GS)
  MPI15K_SENSOR(ac_input_current_s, GS)
  MPI15K_SENSOR(ac_input_current_t, GS)
  MPI15K_SENSOR(ac_output_voltage_r, GS)
  MPI15K_SENSOR(ac_output_voltage_s, GS)
  MPI15K_SENSOR(ac_output_voltage_t, GS)
  MPI15K_SENSOR(ac_output_frequency, GS)
  MPI15K_SENSOR(ac_output_current_r, GS)
  MPI15K_SENSOR(ac_output_current_s, GS)
  MPI15K_SENSOR(ac_output_current_t, GS)
  MPI15K_SENSOR(internal_temperature, GS)
  MPI15K_SENSOR(component_max_temperature, GS)
  MPI15K_SENSOR(external_battery_temperature, GS)
  MPI15K_SENSOR(solar_input_power_1, PS)
  MPI15K_SENSOR(solar_input_power_2, PS)
  MPI15K_SENSOR(battery_power, PS)
  MPI15K_SENSOR(ac_input_active_power_r, PS)
  MPI15K_SENSOR(ac_input_active_power_s, PS)
  MPI15K_SENSOR(ac_input_active_power_t, PS)
  MPI15K_SENSOR(ac_input_total_active_power, PS)
  MPI15K_SENSOR(ac_output_active_power_r, PS)
  MPI15K_SENSOR(ac_output_active_power_s, PS)
  MPI15K_SENSOR(ac_output_active_power_t, PS)
  MPI15K_SENSOR(ac_output_total_active_power, PS)
  MPI15K_SENSOR(ac_output_apparent_power_r, PS)
  MPI15K_SENSOR(ac_output_apparent_power_s, PS)
  MPI15K_SENSOR(ac_output_apparent_power_t, PS)
  MPI15K_SENSOR(ac_output_total_apparent_power, PS)
  MPI15K_SENSOR(ac_output_power_percentage, PS)
  MPI15K_SENSOR(battery_maximum_charge_current, BATS)
  MPI15K_SENSOR(battery_constant_charge_voltage, BATS)
  MPI15K_SENSOR(battery_floating_charge_voltage, BATS)
  MPI15K_SENSOR(battery_stop_charger_current, BATS)
  MPI15K_SENSOR(battery_keep_charged_minutes, BATS)
  MPI15K_SENSOR(battery_recover_charge_voltage, BATS)
  MPI15K_SENSOR(battery_under_voltage, BATS)
  MPI15K_SENSOR(battery_under_voltage_release, BATS)
  MPI15K_SENSOR(battery_weak_voltage_hybrid, BATS)
  MPI15K_SENSOR(battery_weak_voltage_release_hybrid, BATS)
  MPI15K_SENSOR(ac_charger_keep_battery_voltage, BATS)
  MPI15K_SENSOR(battery_temperature_compensation, BATS)
  MPI15K_SENSOR(max_ac_charging_current, BATS)
  MPI15K_SENSOR(battery_discharge_max_current_hybrid, BATS)
  MPI15K_SENSOR(battery_under_soc, BATS)
  MPI15K_SENSOR(battery_under_back_soc, BATS)
  MPI15K_SENSOR(battery_weak_soc_hybrid, BATS)
  MPI15K_SENSOR(battery_weak_back_soc_hybrid, BATS)
  MPI15K_SENSOR(battery_unknown_field_23, BATS)
  MPI15K_SENSOR(generated_energy_total, ET)
  MPI15K_SENSOR(generated_energy_today, ED)
  MPI15K_SENSOR(generated_energy_month, EM)
  MPI15K_SENSOR(generated_energy_year, EY)
  MPI15K_SENSOR(generated_energy_last_completed_hour, EH)
  MPI15K_SENSOR(maximum_feed_in_power, GPMP)
  MPI15K_SENSOR(rated_ac_input_voltage, PIRI)
  MPI15K_SENSOR(rated_ac_input_frequency, PIRI)
  MPI15K_SENSOR(rated_ac_input_current, PIRI)
  MPI15K_SENSOR(rated_ac_output_voltage, PIRI)
  MPI15K_SENSOR(rated_ac_output_current, PIRI)
  MPI15K_SENSOR(rated_mppt_current_per_string, PIRI)
  MPI15K_SENSOR(rated_battery_voltage, PIRI)
  MPI15K_SENSOR(rated_mppt_tracker_count, PIRI)
  MPI15K_SENSOR(default_feed_ac_high_voltage, DI)
  MPI15K_SENSOR(default_feed_ac_low_voltage, DI)
  MPI15K_SENSOR(default_feed_ac_high_frequency, DI)
  MPI15K_SENSOR(default_feed_ac_low_frequency, DI)
  MPI15K_SENSOR(default_mppt_high_voltage, DI)
  MPI15K_SENSOR(default_mppt_low_voltage, DI)
  MPI15K_SENSOR(default_solar_high_voltage, DI)
  MPI15K_SENSOR(default_solar_low_voltage, DI)
  MPI15K_SENSOR(default_solar_high_average_voltage, DI)
  MPI15K_SENSOR(default_lcd_sleep_seconds, DI)
  MPI15K_SENSOR(default_battery_maximum_charge_current, DI)
  MPI15K_SENSOR(default_battery_constant_charge_voltage, DI)
  MPI15K_SENSOR(default_battery_float_charge_voltage, DI)
  MPI15K_SENSOR(default_feed_power_wait_seconds, DI)
  MPI15K_SENSOR(default_battery_under_voltage, DI)
  MPI15K_SENSOR(default_battery_under_back_voltage, DI)
  MPI15K_SENSOR(default_battery_weak_voltage_hybrid, DI)
  MPI15K_SENSOR(default_battery_weak_back_voltage_hybrid, DI)
  MPI15K_SENSOR(default_battery_stop_charge_current, DI)
  MPI15K_SENSOR(default_battery_recover_charge_voltage, DI)

  MPI15K_BINARY_SENSOR(setting_changed, GS)
  MPI15K_BINARY_SENSOR(ac_output_connected, PS)
  MPI15K_BINARY_SENSOR(solar_input_1_working, PS)
  MPI15K_BINARY_SENSOR(solar_input_2_working, PS)
  MPI15K_BINARY_SENSOR(warning_solar_input_1_loss, WS)
  MPI15K_BINARY_SENSOR(warning_solar_input_2_loss, WS)
  MPI15K_BINARY_SENSOR(warning_solar_input_1_voltage_high, WS)
  MPI15K_BINARY_SENSOR(warning_solar_input_2_voltage_high, WS)
  MPI15K_BINARY_SENSOR(warning_battery_under_voltage, WS)
  MPI15K_BINARY_SENSOR(warning_battery_low_voltage, WS)
  MPI15K_BINARY_SENSOR(warning_battery_disconnected, WS)
  MPI15K_BINARY_SENSOR(warning_battery_over_voltage, WS)
  MPI15K_BINARY_SENSOR(warning_battery_low_hybrid, WS)
  MPI15K_BINARY_SENSOR(warning_grid_voltage_high_loss, WS)
  MPI15K_BINARY_SENSOR(warning_grid_voltage_low_loss, WS)
  MPI15K_BINARY_SENSOR(warning_grid_frequency_high_loss, WS)
  MPI15K_BINARY_SENSOR(warning_grid_frequency_low_loss, WS)
  MPI15K_BINARY_SENSOR(warning_ac_input_average_voltage_over, WS)
  MPI15K_BINARY_SENSOR(warning_ac_input_voltage_loss, WS)
  MPI15K_BINARY_SENSOR(warning_ac_input_frequency_loss, WS)
  MPI15K_BINARY_SENSOR(warning_ac_input_island, WS)
  MPI15K_BINARY_SENSOR(warning_ac_input_phase_dislocation, WS)
  MPI15K_BINARY_SENSOR(warning_over_temperature, WS)
  MPI15K_BINARY_SENSOR(warning_overload, WS)
  MPI15K_BINARY_SENSOR(warning_emergency_power_off, WS)
  MPI15K_BINARY_SENSOR(warning_ac_input_wave_loss, WS)
  MPI15K_BINARY_SENSOR(ac_charger_keep_battery_voltage_enabled, BATS)
  MPI15K_BINARY_SENSOR(solar_charge_battery_enabled, HECS)
  MPI15K_BINARY_SENSOR(ac_charge_battery_enabled, HECS)
  MPI15K_BINARY_SENSOR(feed_power_to_utility_enabled, HECS)
  MPI15K_BINARY_SENSOR(battery_discharge_to_loads_solar_normal_enabled, HECS)
  MPI15K_BINARY_SENSOR(battery_discharge_to_loads_solar_loss_enabled, HECS)
  MPI15K_BINARY_SENSOR(battery_discharge_to_grid_solar_normal_enabled, HECS)
  MPI15K_BINARY_SENSOR(battery_discharge_to_grid_solar_loss_enabled, HECS)

protected:
  binary_sensor::BinarySensor *communication_{nullptr};

public:
  void set_communication(binary_sensor::BinarySensor *value) {
    this->communication_ = value;
  }

  MPI15K_TEXT_SENSOR(inverter_serial_number, ID)
  MPI15K_TEXT_SENSOR(inverter_firmware_version, VFW)
  MPI15K_TEXT_SENSOR(inverter_firmware_version_2, VFW2)
  MPI15K_TEXT_SENSOR(inverter_model, MD)
  MPI15K_TEXT_SENSOR(inverter_model_code, DM)
  MPI15K_TEXT_SENSOR(rated_machine_type, PIRI)
  MPI15K_TEXT_SENSOR(rated_topology, PIRI)
  MPI15K_TEXT_SENSOR(rated_parallel_output, PIRI)
  MPI15K_TEXT_SENSOR(last_flag_response, FLAG)
  MPI15K_TEXT_SENSOR(operating_mode, MOD)
  MPI15K_TEXT_SENSOR(battery_power_direction, PS)
  MPI15K_TEXT_SENSOR(dc_ac_power_direction, PS)
  MPI15K_TEXT_SENSOR(line_power_direction, PS)
  MPI15K_TEXT_SENSOR(last_gs_response, GS)
  MPI15K_TEXT_SENSOR(last_ps_response, PS)
  MPI15K_TEXT_SENSOR(last_mod_response, MOD)
  MPI15K_TEXT_SENSOR(last_ws_response, WS)
  MPI15K_TEXT_SENSOR(solar_energy_distribution_priority, HECS)
  MPI15K_TEXT_SENSOR(battery_type, BATS)
  MPI15K_TEXT_SENSOR(inverter_datetime, T)
  MPI15K_TEXT_SENSOR(last_hecs_response, HECS)
  MPI15K_TEXT_SENSOR(last_bats_response, BATS)
  MPI15K_TEXT_SENSOR(last_et_response, ET)
  MPI15K_TEXT_SENSOR(last_ed_response, ED)
  MPI15K_TEXT_SENSOR(last_em_response, EM)
  MPI15K_TEXT_SENSOR(last_ey_response, EY)
  MPI15K_TEXT_SENSOR(last_t_response, T)

protected:
  static constexpr size_t READ_BUFFER_LENGTH = 160;
  static constexpr uint32_t COMMAND_TIMEOUT = 5000;
  static constexpr uint32_t COMMUNICATION_TIMEOUT = 60000;
  // PI17 setters are applied asynchronously. HECS controls have been verified
  // after one second; BATS-backed current limits require a longer delay.
  static constexpr uint32_t HECS_SETTING_SETTLE_DELAY = 1000;
  static constexpr uint32_t BATS_SETTING_SETTLE_DELAY = 60000;
  void poll_due_commands_();
  void process_setting_refresh_();
  void process_read_buffer_();
  ESPTime current_time_() const;
  bool response_payload_valid_(CommandId command,
                               const std::string &frame) const;
  bool validate_bats_fields_(const std::vector<std::string> &fields) const;
  bool validate_hecs_fields_(const std::vector<std::string> &fields) const;
  bool validate_energy_fields_(const std::vector<std::string> &fields) const;
  void handle_response_(const std::string &frame);
  void handle_timeout_();
  void send_command_(CommandId command, const std::string &frame);
  bool queue_command_(CommandId command, const std::string &frame);
  bool command_due_(CommandId command, uint32_t now) const;
  std::string build_frame_(CommandId command) const;
  std::string date_energy_command_(CommandId command) const;
  void mark_command_failed_(CommandId command, bool nak);
  void mark_valid_response_();
  bool parse_gs_(const std::string &payload);
  bool parse_ps_(const std::string &payload);
  bool parse_mod_(const std::string &payload);
  bool parse_ws_(const std::string &payload);
  bool parse_bats_(const std::string &frame);
  bool parse_hecs_(const std::string &frame);
  bool parse_energy_(CommandId command, const std::string &frame);
  bool parse_identity_(CommandId command, const std::string &frame);
  bool parse_rated_defaults_(CommandId command, const std::string &frame);
  bool parse_time_(const std::string &frame);
  void invalidate_nonlive_command_(CommandId command);
  void invalidate_live_command_(CommandId command);
  static void invalidate_text_(text_sensor::TextSensor *entity);
  void update_communication_();
  static std::vector<std::string> split_payload_(const std::string &frame);
  static void publish_number_(sensor::Sensor *entity, const std::string &value,
                              float scale = 1.0f);
  static void publish_setting_number_(number::Number *entity,
                                      const std::string &value,
                                      float scale = 1.0f);
  static void publish_bool_(binary_sensor::BinarySensor *entity,
                            const std::string &value);
  bool queue_setting_(CommandId command, const std::string &frame,
                      float requested_value = NAN,
                      const std::string &requested_option = "");
  void acknowledge_setting_(CommandId command);
  void request_setting_refresh_(CommandId command);
  void complete_setting_readback_(CommandId command);
  void abandon_setting_readback_(CommandId command);
  bool configuration_refresh_deferred_(CommandId command, uint32_t now) const;
  bool is_setting_command_(CommandId command) const;

  std::array<CommandState, static_cast<size_t>(CommandId::CMD_COUNT)>
      commands_{};
  time::RealTimeClock *time_source_{nullptr};
  number::Number *maximum_charge_current_number_{nullptr};
  number::Number *maximum_ac_charge_current_number_{nullptr};
  number::Number *maximum_discharge_current_number_{nullptr};
  select::Select *solar_energy_distribution_priority_select_{nullptr};
  switch_::Switch *ac_charge_battery_enabled_switch_{nullptr};
  uint32_t live_update_interval_{10000};
  uint32_t configuration_update_interval_{900000};
  uint32_t energy_update_interval_{300000};
  uint32_t last_valid_response_{0};
  bool communication_state_{false};
  size_t next_poll_index_{0};
  bool pending_time_sync_{false};
  std::string pending_time_sync_frame_;
  CommandId pending_setting_command_{CommandId::CMD_COUNT};
  float pending_setting_value_{NAN};
  std::string pending_setting_option_;
  CommandId pending_setting_refresh_{CommandId::CMD_COUNT};
  uint32_t setting_refresh_at_{0};

  CommandId active_command_{CommandId::CMD_COUNT};
  uint32_t command_start_millis_{0};
  std::string queued_frame_;
  CommandId queued_command_{CommandId::CMD_COUNT};
  std::array<uint8_t, READ_BUFFER_LENGTH> read_buffer_{};
  size_t read_pos_{0};
};

} // namespace esphome::mpi15k
