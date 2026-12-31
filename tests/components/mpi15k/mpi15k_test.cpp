#include <cmath>

#include <gtest/gtest.h>

#include "esphome/components/mpi15k/mpi15k.h"

namespace esphome::mpi15k {

std::string make_test_response_frame(const std::string &payload) {
  const uint16_t crc = Mpi15k::crc_xmodem(
      reinterpret_cast<const uint8_t *>(payload.data()), payload.size());
  return payload + static_cast<char>(crc >> 8) + static_cast<char>(crc & 0xff) +
         '\r';
}

class TestMpi15k : public Mpi15k {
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

TEST(Mpi15kProtocolTest, BuildsPlainQueries) {
  EXPECT_EQ(Mpi15k::make_query_frame("GS"), "^P003GS\r");
  EXPECT_EQ(Mpi15k::make_query_frame("BATS"), "^P005BATS\r");
}

TEST(Mpi15kProtocolTest, BuildsDatedEnergyQueries) {
  EXPECT_EQ(Mpi15k::make_energy_frame("ED20261024"), "^P014ED20261024093\r");
  EXPECT_EQ(Mpi15k::make_energy_frame("EM202610"), "^P012EM202610254\r");
  EXPECT_EQ(Mpi15k::make_energy_frame("EY2026"), "^P010EY2026167\r");
}

TEST(Mpi15kProtocolTest, BuildsSetters) {
  EXPECT_EQ(Mpi15k::make_setter_frame("DAT261024110859"),
            "^S016DAT261024110859\r");
}

TEST(Mpi15kProtocolTest, ValidatesKnownPi17Responses) {
  const std::string data = "^D00505\xD9\x9F\r";
  const std::string ack = "^1\x0B\xC2\r";
  const std::string nak = "^0\x1B\xE3\r";

  EXPECT_TRUE(Mpi15k::validate_response_crc(data));
  EXPECT_EQ(Mpi15k::classify_response(data), ResponseType::DATA);
  EXPECT_EQ(Mpi15k::classify_response(ack), ResponseType::ACK);
  EXPECT_EQ(Mpi15k::classify_response(nak), ResponseType::NAK);
}

TEST(Mpi15kProtocolTest, RejectsTruncatedOrCorruptedResponses) {
  EXPECT_FALSE(Mpi15k::validate_response_crc("^D00505\xD9\x9F"));
  EXPECT_EQ(Mpi15k::classify_response("^D00505\xD9\x9E\r"),
            ResponseType::INVALID);
}

TEST(Mpi15kParserTest, AcceptsPi17HecsPayloadWithFirmwareCrcDefect) {
  TestMpi15k inverter;
  text_sensor::TextSensor priority;
  inverter.set_solar_energy_distribution_priority(&priority);

  inverter.active_command_ = CommandId::CMD_HECS;
  inverter.handle_response_("^D02101,1,1,0,1,1,0,0,0\x53\x29\r");

  EXPECT_EQ(priority.state, "Load-Battery-Grid");
  EXPECT_NE(inverter.last_valid_response_, 0U);
}

TEST(Mpi15kParserTest, DecodesGeneralStatus) {
  TestMpi15k inverter;
  sensor::Sensor pv_voltage;
  sensor::Sensor battery_voltage;
  sensor::Sensor frequency;
  sensor::Sensor temperature;
  binary_sensor::BinarySensor settings_changed;
  inverter.set_pv_voltage_1(&pv_voltage);
  inverter.set_battery_voltage(&battery_voltage);
  inverter.set_ac_input_frequency(&frequency);
  inverter.set_component_max_temperature(&temperature);
  inverter.set_setting_changed(&settings_changed);

  inverter.parse_gs_(
      "^D1100000,0000,0000,0000,0394,000,+00000,2389,2427,2459,5002,0000,0000,"
      "0000,2378,2434,2455,5001,,,,029,029,000,0\xF8\x6E\r");

  EXPECT_FLOAT_EQ(pv_voltage.state, 0.0f);
  EXPECT_FLOAT_EQ(battery_voltage.state, 39.4f);
  EXPECT_FLOAT_EQ(frequency.state, 50.02f);
  EXPECT_FLOAT_EQ(temperature.state, 29.0f);
  EXPECT_FALSE(settings_changed.state);
}

TEST(Mpi15kParserTest, DecodesPowerStatusModeAndWarnings) {
  TestMpi15k inverter;
  sensor::Sensor pv_power;
  sensor::Sensor total_input;
  binary_sensor::BinarySensor output_connected;
  binary_sensor::BinarySensor solar_loss;
  text_sensor::TextSensor operating_mode;
  text_sensor::TextSensor battery_direction;
  inverter.set_solar_input_power_1(&pv_power);
  inverter.set_ac_input_total_active_power(&total_input);
  inverter.set_ac_output_connected(&output_connected);
  inverter.set_warning_solar_input_1_loss(&solar_loss);
  inverter.set_operating_mode(&operating_mode);
  inverter.set_battery_power_direction(&battery_direction);

  inverter.parse_ps_(make_test_response_frame(
      "^D10100263,00381,,-00855,-03141,-03156,-07152,0000,0000,0000,00000,0193,"
      "0147,0195,00535,003,1,1,1,2,2,1"));
  inverter.parse_mod_("^D00505\xD9\x9F\r");
  inverter.parse_ws_(
      "^D0471,1,0,0,1,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,\x14\x9C\r");

  EXPECT_FLOAT_EQ(pv_power.state, 263.0f);
  EXPECT_FLOAT_EQ(total_input.state, -7152.0f);
  EXPECT_TRUE(output_connected.state);
  EXPECT_EQ(operating_mode.state, "Hybrid mode (Line mode, Grid mode)");
  EXPECT_EQ(battery_direction.state, "Discharging");
  EXPECT_TRUE(solar_loss.state);
}

TEST(Mpi15kParserTest, InvalidatesOnlyTheFailedLiveCommand) {
  TestMpi15k inverter;
  sensor::Sensor pv_voltage;
  sensor::Sensor pv_power;
  binary_sensor::BinarySensor warning;
  inverter.set_pv_voltage_1(&pv_voltage);
  inverter.set_solar_input_power_1(&pv_power);
  inverter.set_warning_solar_input_1_loss(&warning);
  pv_voltage.publish_state(10.0f);
  pv_power.publish_state(20.0f);
  warning.publish_state(true);

  inverter.invalidate_live_command_(CommandId::CMD_GS);
  EXPECT_TRUE(std::isnan(pv_voltage.state));
  EXPECT_FLOAT_EQ(pv_power.state, 20.0f);
  EXPECT_TRUE(warning.state);

  inverter.invalidate_live_command_(CommandId::CMD_WS);
  EXPECT_FALSE(warning.has_state());
}

} // namespace esphome::mpi15k
