#include <array>
#include <cmath>

#include <gtest/gtest.h>

#include "esphome/components/mpi15k/mpi15k.h"

namespace esphome::mpi15k {

std::string make_phase2_test_response_frame(const std::string &payload) {
  const uint16_t crc = Mpi15k::crc_xmodem(
      reinterpret_cast<const uint8_t *>(payload.data()), payload.size());
  return payload + static_cast<char>(crc >> 8) + static_cast<char>(crc & 0xff) +
         '\r';
}

class Mpi15kPhase2Harness : public Mpi15k {
public:
  using Mpi15k::active_command_;
  using Mpi15k::command_start_millis_;
  using Mpi15k::commands_;
  using Mpi15k::handle_response_;
  using Mpi15k::handle_timeout_;
  using Mpi15k::invalidate_live_command_;
  using Mpi15k::last_valid_response_;
  using Mpi15k::mark_valid_response_;
  using Mpi15k::parse_gs_;
  using Mpi15k::parse_mod_;
  using Mpi15k::parse_ps_;
  using Mpi15k::parse_ws_;
  using Mpi15k::update_communication_;
};

TEST(Mpi15kFieldsTest, DecodesEveryGsPositionIncludingEmptyValues) {
  Mpi15kPhase2Harness inverter;
  std::array<sensor::Sensor, 24> sensors;
  const std::array<sensor::Sensor *, 24> fields = {
      &sensors[0],  &sensors[1],  &sensors[2],  &sensors[3],  &sensors[4],
      &sensors[5],  &sensors[6],  &sensors[7],  &sensors[8],  &sensors[9],
      &sensors[10], &sensors[11], &sensors[12], &sensors[13], &sensors[14],
      &sensors[15], &sensors[16], &sensors[17], &sensors[18], &sensors[19],
      &sensors[20], &sensors[21], &sensors[22], &sensors[23]};
  inverter.set_pv_voltage_1(fields[0]);
  inverter.set_pv_voltage_2(fields[1]);
  inverter.set_pv_current_1(fields[2]);
  inverter.set_pv_current_2(fields[3]);
  inverter.set_battery_voltage(fields[4]);
  inverter.set_battery_capacity(fields[5]);
  inverter.set_battery_current(fields[6]);
  inverter.set_ac_input_voltage_r(fields[7]);
  inverter.set_ac_input_voltage_s(fields[8]);
  inverter.set_ac_input_voltage_t(fields[9]);
  inverter.set_ac_input_frequency(fields[10]);
  inverter.set_ac_input_current_r(fields[11]);
  inverter.set_ac_input_current_s(fields[12]);
  inverter.set_ac_input_current_t(fields[13]);
  inverter.set_ac_output_voltage_r(fields[14]);
  inverter.set_ac_output_voltage_s(fields[15]);
  inverter.set_ac_output_voltage_t(fields[16]);
  inverter.set_ac_output_frequency(fields[17]);
  inverter.set_ac_output_current_r(fields[18]);
  inverter.set_ac_output_current_s(fields[19]);
  inverter.set_ac_output_current_t(fields[20]);
  inverter.set_internal_temperature(fields[21]);
  inverter.set_component_max_temperature(fields[22]);
  inverter.set_external_battery_temperature(fields[23]);
  binary_sensor::BinarySensor changed;
  inverter.set_setting_changed(&changed);
  inverter.parse_gs_(
      "^D1100000,0000,0000,0000,0394,000,+00000,2389,2427,2459,5002,0000,0000,"
      "0000,2378,2434,2455,5001,,,,029,029,000,0\xF8\x6E\r");
  const std::array<float, 24> expected = {
      0,      0,      0,      0,   39.4f, 0,  0,      238.9f,
      242.7f, 245.9f, 50.02f, 0,   0,     0,  237.8f, 243.4f,
      245.5f, 50.01f, NAN,    NAN, NAN,   29, 29,     0};
  for (size_t i = 0; i < expected.size(); ++i) {
    if (std::isnan(expected[i]))
      EXPECT_TRUE(std::isnan(sensors[i].state)) << i;
    else
      EXPECT_NEAR(sensors[i].state, expected[i], 0.001f) << i;
  }
  EXPECT_FALSE(changed.state);
}

TEST(Mpi15kFieldsTest, DecodesEveryPsPositionAndEnums) {
  Mpi15kPhase2Harness inverter;
  std::array<sensor::Sensor, 16> values;
  inverter.set_solar_input_power_1(&values[0]);
  inverter.set_solar_input_power_2(&values[1]);
  inverter.set_battery_power(&values[2]);
  inverter.set_ac_input_active_power_r(&values[3]);
  inverter.set_ac_input_active_power_s(&values[4]);
  inverter.set_ac_input_active_power_t(&values[5]);
  inverter.set_ac_input_total_active_power(&values[6]);
  inverter.set_ac_output_active_power_r(&values[7]);
  inverter.set_ac_output_active_power_s(&values[8]);
  inverter.set_ac_output_active_power_t(&values[9]);
  inverter.set_ac_output_total_active_power(&values[10]);
  inverter.set_ac_output_apparent_power_r(&values[11]);
  inverter.set_ac_output_apparent_power_s(&values[12]);
  inverter.set_ac_output_apparent_power_t(&values[13]);
  inverter.set_ac_output_total_apparent_power(&values[14]);
  inverter.set_ac_output_power_percentage(&values[15]);
  binary_sensor::BinarySensor connected, pv1, pv2;
  inverter.set_ac_output_connected(&connected);
  inverter.set_solar_input_1_working(&pv1);
  inverter.set_solar_input_2_working(&pv2);
  text_sensor::TextSensor battery, dc_ac, line;
  inverter.set_battery_power_direction(&battery);
  inverter.set_dc_ac_power_direction(&dc_ac);
  inverter.set_line_power_direction(&line);
  inverter.parse_ps_(
      "^D10100263,00381,,-00855,-03141,-03156,-07152,0000,0000,0000,00000,0193,"
      "0147,0195,00535,003,1,1,1,2,2,1\x32\x1C\r");
  const std::array<float, 16> expected = {263,   381, NAN, -855, -3141, -3156,
                                          -7152, 0,   0,   0,    0,     193,
                                          147,   195, 535, 3};
  for (size_t i = 0; i < expected.size(); ++i) {
    if (std::isnan(expected[i]))
      EXPECT_TRUE(std::isnan(values[i].state)) << i;
    else
      EXPECT_FLOAT_EQ(values[i].state, expected[i]) << i;
  }
  EXPECT_TRUE(connected.state);
  EXPECT_TRUE(pv1.state);
  EXPECT_TRUE(pv2.state);
  EXPECT_EQ(battery.state, "Discharging");
  EXPECT_EQ(dc_ac.state, "DC to AC");
  EXPECT_EQ(line.state, "Input");
}

TEST(Mpi15kFieldsTest, DecodesAllWarningsAndAllModeCodes) {
  Mpi15kPhase2Harness inverter;
  std::array<binary_sensor::BinarySensor, 22> flags;
  inverter.set_warning_solar_input_1_loss(&flags[0]);
  inverter.set_warning_solar_input_2_loss(&flags[1]);
  inverter.set_warning_solar_input_1_voltage_high(&flags[2]);
  inverter.set_warning_solar_input_2_voltage_high(&flags[3]);
  inverter.set_warning_battery_under_voltage(&flags[4]);
  inverter.set_warning_battery_low_voltage(&flags[5]);
  inverter.set_warning_battery_disconnected(&flags[6]);
  inverter.set_warning_battery_over_voltage(&flags[7]);
  inverter.set_warning_battery_low_hybrid(&flags[8]);
  inverter.set_warning_grid_voltage_high_loss(&flags[9]);
  inverter.set_warning_grid_voltage_low_loss(&flags[10]);
  inverter.set_warning_grid_frequency_high_loss(&flags[11]);
  inverter.set_warning_grid_frequency_low_loss(&flags[12]);
  inverter.set_warning_ac_input_average_voltage_over(&flags[13]);
  inverter.set_warning_ac_input_voltage_loss(&flags[14]);
  inverter.set_warning_ac_input_frequency_loss(&flags[15]);
  inverter.set_warning_ac_input_island(&flags[16]);
  inverter.set_warning_ac_input_phase_dislocation(&flags[17]);
  inverter.set_warning_over_temperature(&flags[18]);
  inverter.set_warning_overload(&flags[19]);
  inverter.set_warning_emergency_power_off(&flags[20]);
  inverter.set_warning_ac_input_wave_loss(&flags[21]);
  inverter.parse_ws_(
      "^D0471,1,0,0,1,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,\x14\x9C\r");
  const std::array<bool, 22> expected = {
      true,  true,  false, false, true,  true,  false, false,
      true,  false, false, false, false, false, false, false,
      false, false, false, false, false, false};
  for (size_t i = 0; i < flags.size(); ++i)
    EXPECT_EQ(flags[i].state, expected[i]) << i;

  text_sensor::TextSensor mode;
  inverter.set_operating_mode(&mode);
  const std::array<const char *, 7> names = {
      "Power on mode", "Standby mode", "Bypass mode",
      "Battery mode",  "Fault mode",   "Hybrid mode (Line mode, Grid mode)",
      "Charge mode"};
  for (size_t i = 0; i < names.size(); ++i) {
    inverter.parse_mod_(
        make_phase2_test_response_frame("^D0050" + std::to_string(i)));
    EXPECT_EQ(mode.state, names[i]);
  }
}

TEST(Mpi15kFailureTest, TimeoutCrcAndNakOnlyInvalidateCurrentLiveCommand) {
  Mpi15kPhase2Harness inverter;
  sensor::Sensor voltage, power;
  inverter.set_pv_voltage_1(&voltage);
  inverter.set_solar_input_power_1(&power);
  voltage.publish_state(42);
  power.publish_state(100);
  inverter.active_command_ = CommandId::CMD_GS;
  inverter.command_start_millis_ = esphome::millis() - 5001;
  inverter.handle_timeout_();
  EXPECT_TRUE(std::isnan(voltage.state));
  EXPECT_FLOAT_EQ(power.state, 100);
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_GS)].nak_disabled);

  voltage.publish_state(42);
  inverter.active_command_ = CommandId::CMD_GS;
  inverter.handle_response_("^D00505\xD9\x9E\r");
  EXPECT_TRUE(std::isnan(voltage.state));
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_GS)].nak_disabled);

  voltage.publish_state(42);
  inverter.active_command_ = CommandId::CMD_GS;
  inverter.handle_response_("^0\x1B\xE3\r");
  EXPECT_TRUE(std::isnan(voltage.state));
  EXPECT_TRUE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_GS)].nak_disabled);
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_PS)].nak_disabled);
  EXPECT_FLOAT_EQ(power.state, 100);
}

TEST(Mpi15kFailureTest,
     InvalidatesModeAndDirectionTextWithoutPublishingEmptyValue) {
  Mpi15kPhase2Harness inverter;
  text_sensor::TextSensor mode, direction;
  inverter.set_operating_mode(&mode);
  inverter.set_battery_power_direction(&direction);
  mode.publish_state("Hybrid mode (Line mode, Grid mode)");
  direction.publish_state("Charging");
  inverter.invalidate_live_command_(CommandId::CMD_MOD);
  EXPECT_FALSE(mode.has_state());
  EXPECT_TRUE(direction.has_state());
  inverter.invalidate_live_command_(CommandId::CMD_PS);
  EXPECT_FALSE(direction.has_state());
  mode.publish_state("Hybrid mode (Line mode, Grid mode)");
  EXPECT_TRUE(mode.has_state());
}

TEST(Mpi15kFailureTest,
     CommunicationRequiresAValidResponseAndExpiresAtSixtySeconds) {
  Mpi15kPhase2Harness inverter;
  binary_sensor::BinarySensor communication;
  inverter.set_communication(&communication);
  inverter.active_command_ = CommandId::CMD_GS;
  inverter.handle_response_("^D00505\xD9\x9E\r");
  EXPECT_FALSE(communication.has_state());
  inverter.active_command_ = CommandId::CMD_MOD;
  inverter.handle_response_("^D00505\xD9\x9F\r");
  EXPECT_TRUE(communication.state);
  inverter.last_valid_response_ = esphome::millis() - 59999;
  inverter.update_communication_();
  EXPECT_TRUE(communication.state);
  inverter.last_valid_response_ = esphome::millis() - 60001;
  inverter.update_communication_();
  EXPECT_FALSE(communication.state);
  inverter.active_command_ = CommandId::CMD_GS;
  inverter.handle_response_("^0\x1B\xE3\r");
  EXPECT_TRUE(communication.state);
}

} // namespace esphome::mpi15k
