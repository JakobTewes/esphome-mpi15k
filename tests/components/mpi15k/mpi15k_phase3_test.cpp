#include <array>
#include <cmath>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "esphome/components/mpi15k/mpi15k.h"

namespace esphome::mpi15k {

class Phase3Harness : public Mpi15k {
public:
  using Mpi15k::active_command_;
  using Mpi15k::build_frame_;
  using Mpi15k::command_due_;
  using Mpi15k::command_start_millis_;
  using Mpi15k::commands_;
  using Mpi15k::date_energy_command_;
  using Mpi15k::handle_response_;
  using Mpi15k::handle_timeout_;
  using Mpi15k::invalidate_nonlive_command_;
  using Mpi15k::mark_command_failed_;
  using Mpi15k::next_poll_index_;
  using Mpi15k::parse_bats_;
  using Mpi15k::parse_energy_;
  using Mpi15k::parse_hecs_;
  using Mpi15k::parse_identity_;
  using Mpi15k::parse_ps_;
  using Mpi15k::parse_time_;
  using Mpi15k::pending_time_sync_;
  using Mpi15k::pending_time_sync_frame_;
  using Mpi15k::poll_due_commands_;
  using Mpi15k::queued_command_;
  using Mpi15k::queued_frame_;
  using Mpi15k::response_payload_valid_;
  using Mpi15k::time_source_;
};

class FixedClock : public time::RealTimeClock {
public:
  time_t current{0};
  time_t timestamp_now() override { return current; }
  void update() override {}
};

std::string frame(const std::string &data) {
  const uint16_t crc = Mpi15k::crc_xmodem(
      reinterpret_cast<const uint8_t *>(data.data()), data.size());
  return data + static_cast<char>(crc >> 8) + static_cast<char>(crc & 0xff) +
         '\r';
}

TEST(Mpi15kPhase3Test, BatterySettingsDecodeAllPositionsAndOptionalSocFields) {
  Phase3Harness inverter;
  std::array<sensor::Sensor, 19> values;
  inverter.set_battery_maximum_charge_current(&values[0]);
  inverter.set_battery_constant_charge_voltage(&values[1]);
  inverter.set_battery_floating_charge_voltage(&values[2]);
  inverter.set_battery_stop_charger_current(&values[3]);
  inverter.set_battery_keep_charged_minutes(&values[4]);
  inverter.set_battery_recover_charge_voltage(&values[5]);
  inverter.set_battery_under_voltage(&values[6]);
  inverter.set_battery_under_voltage_release(&values[7]);
  inverter.set_battery_weak_voltage_hybrid(&values[8]);
  inverter.set_battery_weak_voltage_release_hybrid(&values[9]);
  inverter.set_ac_charger_keep_battery_voltage(&values[10]);
  inverter.set_battery_temperature_compensation(&values[11]);
  inverter.set_max_ac_charging_current(&values[12]);
  inverter.set_battery_discharge_max_current_hybrid(&values[13]);
  inverter.set_battery_under_soc(&values[14]);
  inverter.set_battery_under_back_soc(&values[15]);
  inverter.set_battery_weak_soc_hybrid(&values[16]);
  inverter.set_battery_weak_back_soc_hybrid(&values[17]);
  inverter.set_battery_unknown_field_23(&values[18]);
  binary_sensor::BinarySensor enabled;
  inverter.set_ac_charger_keep_battery_voltage_enabled(&enabled);
  text_sensor::TextSensor type;
  inverter.set_battery_type(&type);
  inverter.parse_bats_(
      frame("^D0941750,0560,0540,0000,060,0530,0420,0480,0480,0540,0,,,0,0480,"
            "000,0100,0175,010,020,020,080,0"));
  const std::array<float, 19> expected = {175, 56, 54, 0,  60, 53, 42,
                                          48,  48, 54, 48, 0,  10, 175,
                                          10,  20, 20, 80, 0};
  for (size_t i = 0; i < values.size(); ++i)
    EXPECT_FLOAT_EQ(values[i].state, expected[i]) << i;
  EXPECT_EQ(type.state, "Ordinary");
  EXPECT_FALSE(enabled.state);
  inverter.parse_bats_(frame("^D0762160,0584,0584,0000,060,0530,0420,0512,0420,"
                             "0512,1,,,0,0480,000,0010,0375"));
  EXPECT_FLOAT_EQ(values[0].state, 216);
  EXPECT_EQ(type.state, "Li-Fe");
  for (size_t i = 14; i < values.size(); ++i)
    EXPECT_TRUE(std::isnan(values[i].state)) << i;
}

TEST(Mpi15kPhase3Test, DecodesHecsFlagsAndPriority) {
  Phase3Harness inverter;
  text_sensor::TextSensor priority;
  inverter.set_solar_energy_distribution_priority(&priority);
  std::array<binary_sensor::BinarySensor, 7> flags;
  inverter.set_solar_charge_battery_enabled(&flags[0]);
  inverter.set_ac_charge_battery_enabled(&flags[1]);
  inverter.set_feed_power_to_utility_enabled(&flags[2]);
  inverter.set_battery_discharge_to_loads_solar_normal_enabled(&flags[3]);
  inverter.set_battery_discharge_to_loads_solar_loss_enabled(&flags[4]);
  inverter.set_battery_discharge_to_grid_solar_normal_enabled(&flags[5]);
  inverter.set_battery_discharge_to_grid_solar_loss_enabled(&flags[6]);
  inverter.parse_hecs_(frame("^D01901,1,0,1,0,1,0,1,0"));
  EXPECT_EQ(priority.state, "Load-Battery-Grid");
  for (size_t i = 0; i < flags.size(); ++i)
    EXPECT_EQ(flags[i].state, i % 2 == 0) << i;
}

TEST(Mpi15kPhase3Test, EnergyUnitsAndTimeAreSeparateCommands) {
  Phase3Harness inverter;
  sensor::Sensor total, today, month, year;
  text_sensor::TextSensor datetime;
  inverter.set_generated_energy_total(&total);
  inverter.set_generated_energy_today(&today);
  inverter.set_generated_energy_month(&month);
  inverter.set_generated_energy_year(&year);
  inverter.set_inverter_datetime(&datetime);
  inverter.parse_energy_(CommandId::CMD_ET, frame("^D01100006591"));
  inverter.parse_energy_(CommandId::CMD_ED, frame("^D009000091"));
  inverter.parse_energy_(CommandId::CMD_EM, frame("^D01000006591"));
  inverter.parse_energy_(CommandId::CMD_EY, frame("^D01100006591"));
  inverter.parse_time_(frame("^D01720210521234743"));
  EXPECT_FLOAT_EQ(total.state, 6591);
  EXPECT_FLOAT_EQ(today.state, 91);
  EXPECT_FLOAT_EQ(month.state, 6591);
  EXPECT_FLOAT_EQ(year.state, 6591);
  EXPECT_EQ(datetime.state, "20210521234743");
}

TEST(Mpi15kPhase3Test, ParsesFixtureBackedIdentityAndReadOnlyValues) {
  Phase3Harness inverter;
  text_sensor::TextSensor serial, firmware, firmware2, model, model_code;
  sensor::Sensor hour, feed_in;
  inverter.set_inverter_serial_number(&serial);
  inverter.set_inverter_firmware_version(&firmware);
  inverter.set_inverter_firmware_version_2(&firmware2);
  inverter.set_inverter_model(&model);
  inverter.set_inverter_model_code(&model_code);
  inverter.set_generated_energy_last_completed_hour(&hour);
  inverter.set_maximum_feed_in_power(&feed_in);

  inverter.parse_identity_(CommandId::CMD_ID,
                           frame("^D0251400000000000000000000"));
  inverter.parse_identity_(CommandId::CMD_VFW, frame("^D017VERFW:00001.01"));
  inverter.parse_identity_(CommandId::CMD_VFW2, frame("^D018VERFW2:00001.01"));
  inverter.parse_identity_(CommandId::CMD_MD,
                           frame("^D037003,015000,99,3,3,2300,2300,04,120"));
  inverter.parse_identity_(CommandId::CMD_DM, frame("^D006058"));
  inverter.parse_energy_(CommandId::CMD_EH, frame("^D00801573"));
  inverter.parse_energy_(CommandId::CMD_GPMP, frame("^D00815000"));

  EXPECT_EQ(serial.state, "1400000000000000000000");
  EXPECT_EQ(firmware.state, "00001.01");
  EXPECT_EQ(firmware2.state, "00001.01");
  EXPECT_EQ(model.state, "Infini-Solar WP (12K/15K)");
  EXPECT_EQ(model_code.state, "058");
  EXPECT_FLOAT_EQ(hour.state, 1573);
  EXPECT_FLOAT_EQ(feed_in.state, 15000);
}

TEST(Mpi15kPhase3Test, DateQueriesAndManualSyncRequireAValidClock) {
  Phase3Harness inverter;
  FixedClock clock;
  inverter.set_time_source(&clock);
  EXPECT_TRUE(inverter.build_frame_(CommandId::CMD_ED).empty());
  EXPECT_FALSE(inverter.queue_time_sync());
  clock.current = 1792840139; // 2026-10-24 11:08:59 UTC
  auto now = clock.now();
  ASSERT_TRUE(now.is_valid());
  EXPECT_EQ(inverter.build_frame_(CommandId::CMD_ED), "^P014ED20261024093\r");
  EXPECT_EQ(inverter.build_frame_(CommandId::CMD_EM), "^P012EM202609006\r");
  EXPECT_EQ(inverter.build_frame_(CommandId::CMD_EY), "^P010EY2026167\r");
  EXPECT_EQ(inverter.build_frame_(CommandId::CMD_EH), "^P016EH2026102410196\r");
  clock.current = 1798804800; // 2027-01-01 12:00:00 UTC
  EXPECT_EQ(inverter.build_frame_(CommandId::CMD_EM), "^P012EM202612000\r");
  clock.current = 1792840139;
  ASSERT_TRUE(inverter.queue_time_sync());
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_DAT);
  EXPECT_EQ(inverter.queued_frame_, "^S016DAT261024110859\r");
  EXPECT_FALSE(inverter.queue_time_sync()); // no duplicate while queued
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.queued_frame_.clear();
  inverter.active_command_ = CommandId::CMD_GS;
  EXPECT_TRUE(
      inverter
          .queue_time_sync()); // manual request accepted while poll is active
  EXPECT_FALSE(inverter.queue_time_sync()); // no duplicate while pending
  inverter.active_command_ = CommandId::CMD_COUNT;
  inverter.next_poll_index_ = static_cast<size_t>(CommandId::CMD_ED);
  inverter.enable_command(CommandId::CMD_ED);
  inverter.poll_due_commands_();
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_ED);
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.queued_frame_.clear();
  auto &ed = inverter.commands_[static_cast<size_t>(CommandId::CMD_ED)];
  ed.attempted = true;
  ed.last_attempt = esphome::millis();
  inverter.poll_due_commands_();
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_DAT);
  EXPECT_FALSE(inverter.pending_time_sync_);
  EXPECT_EQ(inverter.queued_frame_, "^S016DAT261024110859\r");
  FixedClock future_clock;
  inverter.set_time_source(&future_clock);
  future_clock.current =
      4102444800; // 2100-01-01 UTC: PI17 DAT supports two-digit years only.
  EXPECT_FALSE(inverter.queue_time_sync());
  future_clock.current = 0;
  EXPECT_TRUE(inverter.build_frame_(CommandId::CMD_EY).empty());
}

TEST(Mpi15kPhase3Test, DatAckNakAndTimeoutRemainManualAndCommandLocal) {
  Phase3Harness inverter;
  FixedClock clock;
  inverter.set_time_source(&clock);
  clock.current = 1792840139;
  inverter.enable_command(CommandId::CMD_GS);

  inverter.active_command_ = CommandId::CMD_DAT;
  inverter.commands_[static_cast<size_t>(CommandId::CMD_DAT)].pending = true;
  inverter.handle_response_("^1\x0B\xC2\r");
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_DAT)].pending);
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_DAT)].nak_disabled);
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_GS)].nak_disabled);

  inverter.active_command_ = CommandId::CMD_DAT;
  inverter.commands_[static_cast<size_t>(CommandId::CMD_DAT)].pending = true;
  inverter.handle_response_("^0\x1B\xE3\r");
  EXPECT_TRUE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_DAT)].nak_disabled);
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_GS)].nak_disabled);

  inverter.commands_[static_cast<size_t>(CommandId::CMD_DAT)].nak_disabled =
      false;
  inverter.active_command_ = CommandId::CMD_DAT;
  inverter.commands_[static_cast<size_t>(CommandId::CMD_DAT)].pending = true;
  inverter.command_start_millis_ = esphome::millis() - 5001;
  inverter.handle_timeout_();
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_DAT)].pending);
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_DAT)].nak_disabled);
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_GS)].nak_disabled);

  EXPECT_TRUE(inverter.queue_time_sync());
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_DAT);
}

TEST(Mpi15kPhase3Test, NakOnlyInvalidatesOneNonLiveCommand) {
  Phase3Harness inverter;
  sensor::Sensor total, month, voltage;
  inverter.set_generated_energy_total(&total);
  inverter.set_generated_energy_month(&month);
  inverter.set_battery_constant_charge_voltage(&voltage);
  total.publish_state(100);
  month.publish_state(20);
  voltage.publish_state(53);
  inverter.mark_command_failed_(CommandId::CMD_ET, false);
  EXPECT_FLOAT_EQ(total.state, 100);
  inverter.mark_command_failed_(CommandId::CMD_ET, true);
  EXPECT_TRUE(std::isnan(total.state));
  EXPECT_FLOAT_EQ(month.state, 20);
  EXPECT_FLOAT_EQ(voltage.state, 53);
  EXPECT_TRUE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_ET)].nak_disabled);
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_EM)].nak_disabled);
}

TEST(Mpi15kPhase3Test, ValidatesKnownPayloadShapesBeforePublishing) {
  Phase3Harness inverter;
  const std::string gs =
      frame("^D1100000,0000,0000,0000,0394,000,+00000,2389,2427,2459,5002,0000,"
            "0000,0000,2378,2434,2455,5001,,,,029,029,000,0");
  const std::string ps =
      frame("^D10100263,00381,,-00855,-03141,-03156,-07152,0000,0000,0000,"
            "00000,0193,0147,0195,00535,003,1,1,1,2,2,1");
  const std::string mod = frame("^D00505");
  const std::string ws =
      frame("^D0471,1,0,0,1,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,");
  const std::string bats18 = frame("^D0762000,0584,0576,0000,000,0576,0460,"
                                   "0510,0460,0510,1,,,1,0540,000,2000,0250");
  const std::string bats23 =
      frame("^D0941750,0560,0540,0000,060,0530,0420,0480,0480,0540,0,,,0,0480,"
            "000,0100,0175,010,020,020,080,0");
  const std::string hecs = frame("^D01900,0,0,0,0,0,0,0,0");
  const std::string et = frame("^D01100006591");
  const std::string ed = frame("^D009000091");
  const std::string em = frame("^D01000006591");
  const std::string ey = frame("^D01100006591");
  const std::string time = frame("^D01720210521234743");
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_GS, gs));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_PS, ps));
  const std::string ps_alt =
      frame("^D10100271,00381,,-00756,-02491,-02401,-05648,0000,0000,0000,"
            "00000,0193,0147,0194,00534,003,1,1,1,2,2,1");
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_PS, ps_alt));
  EXPECT_FALSE(inverter.response_payload_valid_(
      CommandId::CMD_PS,
      frame("^D10100263,00381,,-00855,-03141,-03156,-07152,0000,0000,0000,"
            "00000,0193,0147,0195,00535,003,1,1,1,2,2,12")));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_MOD, mod));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_WS, ws));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_BATS, bats18));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_BATS, bats23));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_HECS, hecs));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_ET, et));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_ED, ed));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_EM, em));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_EY, ey));
  EXPECT_TRUE(inverter.response_payload_valid_(CommandId::CMD_T, time));
  EXPECT_FALSE(inverter.response_payload_valid_(
      CommandId::CMD_WS,
      frame("^D0471,1,0,0,1,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,")));
}

TEST(Mpi15kPhase3Test, ShortOrMalformedSettingsDoNotOverwritePublishedValues) {
  Phase3Harness inverter;
  sensor::Sensor voltage, total;
  binary_sensor::BinarySensor charging;
  inverter.set_battery_constant_charge_voltage(&voltage);
  inverter.set_generated_energy_total(&total);
  inverter.set_solar_charge_battery_enabled(&charging);
  voltage.publish_state(55);
  total.publish_state(100);
  charging.publish_state(true);
  inverter.parse_bats_(frame("^D008000"));
  inverter.parse_hecs_(frame("^D008000"));
  inverter.parse_energy_(CommandId::CMD_ET, frame("^D0081,2"));
  EXPECT_FLOAT_EQ(voltage.state, 55);
  EXPECT_FLOAT_EQ(total.state, 100);
  EXPECT_TRUE(charging.state);
  EXPECT_FALSE(inverter.parse_hecs_(frame("^D01901,?,0,1,0,1,0,1,0")));
  EXPECT_TRUE(charging.state);
  EXPECT_FALSE(inverter.parse_bats_(
      frame("^D0941750,0560,0540,0000,060,0530,0420,0480,0480,0540,0,,,0,0480,"
            "000,0100,X175,010,020,020,080,0")));
  EXPECT_FLOAT_EQ(voltage.state, 55);
}

TEST(Mpi15kPhase3Test,
     EmptyPsBatteryPowerIsAcceptedWithoutShiftingLaterFields) {
  Phase3Harness inverter;
  sensor::Sensor battery_power, ac_input_r, total_input;
  binary_sensor::BinarySensor connected;
  inverter.set_battery_power(&battery_power);
  inverter.set_ac_input_active_power_r(&ac_input_r);
  inverter.set_ac_input_total_active_power(&total_input);
  inverter.set_ac_output_connected(&connected);
  EXPECT_TRUE(inverter.parse_ps_(
      frame("^D10100263,00381,,-00855,-03141,-03156,-07152,0000,0000,0000,"
            "00000,0193,0147,0195,00535,003,1,1,1,2,2,1")));
  EXPECT_TRUE(std::isnan(battery_power.state));
  EXPECT_FLOAT_EQ(ac_input_r.state, -855);
  EXPECT_FLOAT_EQ(total_input.state, -7152);
  EXPECT_TRUE(connected.state);
}

TEST(Mpi15kPhase3Test, InvalidEnergyAndTimeDoNotPublishPartialValues) {
  Phase3Harness inverter;
  sensor::Sensor total;
  text_sensor::TextSensor datetime;
  inverter.set_generated_energy_total(&total);
  inverter.set_inverter_datetime(&datetime);
  total.publish_state(42);
  datetime.publish_state("20210521234743");
  EXPECT_FALSE(inverter.parse_energy_(CommandId::CMD_ET, frame("^D008-31")));
  EXPECT_FLOAT_EQ(total.state, 42);
  EXPECT_FALSE(inverter.parse_time_(frame("^D0172021052123474X")));
  EXPECT_EQ(datetime.state, "20210521234743");
}

TEST(Mpi15kPhase3Test, NakForConfigurationInvalidatesOnlyThatGroup) {
  Phase3Harness inverter;
  sensor::Sensor voltage, total;
  binary_sensor::BinarySensor charging;
  inverter.set_battery_constant_charge_voltage(&voltage);
  inverter.set_generated_energy_total(&total);
  inverter.set_solar_charge_battery_enabled(&charging);
  voltage.publish_state(55);
  total.publish_state(100);
  charging.publish_state(true);
  inverter.active_command_ = CommandId::CMD_BATS;
  inverter.handle_response_("^0\x1B\xE3\r");
  EXPECT_TRUE(std::isnan(voltage.state));
  EXPECT_FLOAT_EQ(total.state, 100);
  EXPECT_TRUE(charging.state);
  EXPECT_TRUE(inverter.commands_[static_cast<size_t>(CommandId::CMD_BATS)]
                  .nak_disabled);
}

TEST(Mpi15kPhase3Test, RoundRobinServesEnergyDespiteRepeatedLiveTimeouts) {
  Phase3Harness inverter;
  inverter.set_live_update_interval(1);
  inverter.enable_command(CommandId::CMD_GS);
  inverter.enable_command(CommandId::CMD_PS);
  inverter.enable_command(CommandId::CMD_ET);
  const std::array<CommandId, 3> order = {CommandId::CMD_GS, CommandId::CMD_PS,
                                          CommandId::CMD_ET};
  for (CommandId command : order) {
    inverter.poll_due_commands_();
    EXPECT_EQ(inverter.queued_command_, command);
    inverter.queued_command_ = CommandId::CMD_COUNT;
    inverter.queued_frame_.clear();
    inverter.commands_[static_cast<size_t>(command)].attempted =
        false; // immediately due again
  }
  EXPECT_EQ(inverter.next_poll_index_, static_cast<size_t>(CommandId::CMD_ED));
}

TEST(Mpi15kPhase3Test, SchedulerUsesPerCommandAttemptAndDoesNotStarveEnergy) {
  Phase3Harness inverter;
  inverter.set_live_update_interval(10000);
  inverter.set_energy_update_interval(300000);
  inverter.enable_command(CommandId::CMD_GS);
  inverter.enable_command(CommandId::CMD_ET);
  inverter.poll_due_commands_();
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_GS);
  // Simulate a completed attempt for GS, keep ET unattempted.
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.queued_frame_.clear();
  auto &gs = inverter.commands_[static_cast<size_t>(CommandId::CMD_GS)];
  gs.attempted = true;
  gs.last_attempt = esphome::millis();
  gs.nak_disabled = true;
  inverter.poll_due_commands_();
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_ET);
  EXPECT_TRUE(inverter.command_due_(CommandId::CMD_ET, esphome::millis()));

  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.queued_frame_.clear();
  inverter.commands_[static_cast<size_t>(CommandId::CMD_ET)].nak_disabled =
      true;
  inverter.commands_[static_cast<size_t>(CommandId::CMD_GS)].attempted = false;
  inverter.commands_[static_cast<size_t>(CommandId::CMD_GS)].nak_disabled =
      false;
  inverter.poll_due_commands_();
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_GS);
}

} // namespace esphome::mpi15k
