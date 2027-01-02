#include <cmath>
#include <string>

#include "esphome/components/mpi15k/mpi15k.h"
#include <gtest/gtest.h>

namespace esphome::mpi15k {
class ReferenceHarness : public Mpi15k {
public:
  using Mpi15k::active_command_;
  using Mpi15k::command_start_millis_;
  using Mpi15k::commands_;
  using Mpi15k::handle_response_;
  using Mpi15k::handle_timeout_;
  using Mpi15k::response_payload_valid_;
};

// Captured payloads lacked wire CRC; append a reconstructed CRC for transport
// tests.
static std::string frame(const std::string &payload) {
  const auto crc = Mpi15k::crc_xmodem(
      reinterpret_cast<const uint8_t *>(payload.data()), payload.size());
  return payload + static_cast<char>(crc >> 8) + static_cast<char>(crc) + '\r';
}
static const std::string PIRI =
    "^D0552300,500,0434,2300,0434,0187,0480,2,10,0,0,0,0,02,00";
static const std::string DI =
    "^D1232875,1840,5150,4750,8500,3500,9000,3000,2530,02,0600,0560,0540,060,"
    "0000,0000,0000,0000,0420,0480,0480,0540,0000,060,0530";
static const std::string FLAG =
    "^D0441,1,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0";

TEST(Mpi15kReference, FrameAndRatings) {
  EXPECT_EQ(
      Mpi15k::crc_xmodem(reinterpret_cast<const uint8_t *>("123456789"), 9),
      0x31c3);
  EXPECT_EQ(Mpi15k::make_query_frame("PIRI"), "^P005PIRI\r");
  EXPECT_EQ(Mpi15k::make_query_frame("DI"), "^P003DI\r");
  ReferenceHarness inv;
  sensor::Sensor voltage, frequency, tracker;
  text_sensor::TextSensor machine, topology, parallel;
  inv.set_rated_ac_input_voltage(&voltage);
  inv.set_rated_ac_input_frequency(&frequency);
  inv.set_rated_mppt_tracker_count(&tracker);
  inv.set_rated_machine_type(&machine);
  inv.set_rated_topology(&topology);
  inv.set_rated_parallel_output(&parallel);
  inv.active_command_ = CommandId::CMD_PIRI;
  inv.handle_response_(frame(PIRI));
  EXPECT_FLOAT_EQ(voltage.state, 230.0f);
  EXPECT_FLOAT_EQ(frequency.state, 50.0f);
  EXPECT_FLOAT_EQ(tracker.state, 2.0f);
  EXPECT_EQ(machine.state, "Hybrid");
  EXPECT_EQ(topology.state, "Transformerless");
  EXPECT_EQ(parallel.state, "Disabled");
  EXPECT_TRUE(inv.response_payload_valid_(
      CommandId::CMD_PIRI,
      frame("^D0452400,500,0416,2400,0416,0187,0480,2,10,0,1")));
  EXPECT_FALSE(inv.response_payload_valid_(
      CommandId::CMD_PIRI,
      frame("^D0452400,500,0416,2400,0416,0187,0480,2,10,0")));
  EXPECT_FALSE(inv.response_payload_valid_(
      CommandId::CMD_PIRI,
      frame("^D0452400,500,0416,2400,0416,0187,0480,2,10,2,1")));
  EXPECT_FALSE(inv.response_payload_valid_(
      CommandId::CMD_PIRI,
      frame(
          "^D04599999999999999999999,500,0416,2400,0416,0187,0480,2,10,0,1")));
}

TEST(Mpi15kReference, DefaultsAndDiagnosticFlags) {
  ReferenceHarness inv;
  sensor::Sensor frequency, lcd, charge, recover;
  text_sensor::TextSensor raw;
  inv.set_default_feed_ac_high_frequency(&frequency);
  inv.set_default_lcd_sleep_seconds(&lcd);
  inv.set_default_battery_maximum_charge_current(&charge);
  inv.set_default_battery_recover_charge_voltage(&recover);
  inv.set_last_flag_response(&raw);
  inv.active_command_ = CommandId::CMD_DI;
  inv.handle_response_(frame(DI));
  EXPECT_FLOAT_EQ(frequency.state, 51.5f);
  EXPECT_FLOAT_EQ(lcd.state, 60.0f);
  EXPECT_FLOAT_EQ(charge.state, 60.0f);
  EXPECT_FLOAT_EQ(recover.state, 53.0f);
  inv.active_command_ = CommandId::CMD_FLAG;
  inv.handle_response_(frame(FLAG));
  EXPECT_EQ(raw.state, FLAG);
  EXPECT_FALSE(
      inv.response_payload_valid_(CommandId::CMD_DI, frame(DI + ",1")));
  EXPECT_FALSE(
      inv.response_payload_valid_(CommandId::CMD_FLAG, frame(FLAG + ",0")));
  EXPECT_FALSE(
      inv.response_payload_valid_(CommandId::CMD_FLAG, frame("^D0441,2,1")));
}

TEST(Mpi15kReference, FailureDoesNotPublishPartialValuesAndNakInvalidates) {
  ReferenceHarness inv;
  sensor::Sensor voltage;
  inv.set_rated_ac_input_voltage(&voltage);
  inv.active_command_ = CommandId::CMD_PIRI;
  inv.handle_response_(frame(PIRI));
  EXPECT_FLOAT_EQ(voltage.state, 230.0f);
  inv.active_command_ = CommandId::CMD_PIRI;
  inv.handle_response_(frame("^D0459999,500,broken"));
  EXPECT_FLOAT_EQ(voltage.state, 230.0f);
  auto bad_crc = frame(PIRI);
  bad_crc[bad_crc.size() - 2] ^= 1;
  inv.active_command_ = CommandId::CMD_PIRI;
  inv.handle_response_(bad_crc);
  EXPECT_FLOAT_EQ(voltage.state, 230.0f);
  inv.active_command_ = CommandId::CMD_PIRI;
  inv.handle_response_("^0\x1B\xE3\r");
  EXPECT_TRUE(std::isnan(voltage.state));
  EXPECT_TRUE(
      inv.commands_[static_cast<size_t>(CommandId::CMD_PIRI)].nak_disabled);
  inv.active_command_ = CommandId::CMD_PIRI;
  inv.handle_response_(frame(PIRI));
  EXPECT_FLOAT_EQ(voltage.state, 230.0f);
}
} // namespace esphome::mpi15k
