#include <cmath>
#include <string>

#include <gtest/gtest.h>

#include "esphome/components/mpi15k/mpi15k.h"

namespace esphome::mpi15k {

class Phase4Harness : public Mpi15k {
public:
  using Mpi15k::active_command_;
  using Mpi15k::command_start_millis_;
  using Mpi15k::commands_;
  using Mpi15k::handle_response_;
  using Mpi15k::handle_timeout_;
  using Mpi15k::parse_bats_;
  using Mpi15k::parse_hecs_;
  using Mpi15k::pending_setting_command_;
  using Mpi15k::pending_setting_refresh_;
  using Mpi15k::poll_due_commands_;
  using Mpi15k::process_setting_refresh_;
  using Mpi15k::queued_command_;
  using Mpi15k::queued_frame_;
  using Mpi15k::setting_refresh_at_;
};

class TestNumber : public number::Number {
protected:
  void control(float) override {}
};

class TestSelect : public select::Select {
protected:
  void control(const std::string &) override {}
};

std::string phase4_frame(const std::string &data) {
  const uint16_t crc = Mpi15k::crc_xmodem(
      reinterpret_cast<const uint8_t *>(data.data()), data.size());
  return data + static_cast<char>(crc >> 8) + static_cast<char>(crc & 0xff) +
         '\r';
}

TEST(Mpi15kPhase4Test, SetterFramesUsePi17UnitsAndRejectInvalidValues) {
  Phase4Harness inverter;
  EXPECT_TRUE(inverter.queue_maximum_charge_current(120.0f));
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_MCHGC);
  EXPECT_EQ(inverter.queued_frame_, "^S010MCHGC1200\r");
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.queued_frame_.clear();
  inverter.pending_setting_command_ = CommandId::CMD_COUNT;

  EXPECT_TRUE(inverter.queue_maximum_ac_charge_current(12.3f));
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_MUCHGC);
  EXPECT_EQ(inverter.queued_frame_, "^S011MUCHGC0123\r");
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.queued_frame_.clear();
  inverter.pending_setting_command_ = CommandId::CMD_COUNT;

  EXPECT_TRUE(inverter.queue_maximum_discharge_current(175.0f));
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_BDCM);
  EXPECT_EQ(inverter.queued_frame_, "^S009BDCM0175\r");
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.queued_frame_.clear();
  inverter.pending_setting_command_ = CommandId::CMD_COUNT;

  EXPECT_TRUE(
      inverter.queue_solar_energy_distribution_priority("Load-Grid-Battery"));
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_SEP);
  EXPECT_EQ(inverter.queued_frame_, "^S006SEP02\r");
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.queued_frame_.clear();
  inverter.pending_setting_command_ = CommandId::CMD_COUNT;

  EXPECT_TRUE(inverter.queue_ac_charge_battery_enabled(true));
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_EDB);
  EXPECT_EQ(inverter.queued_frame_, "^S005EDB1\r");

  EXPECT_FALSE(inverter.queue_maximum_charge_current(-0.1f));
  EXPECT_FALSE(inverter.queue_maximum_charge_current(300.0f));
  EXPECT_FALSE(inverter.queue_maximum_discharge_current(1.5f));
  EXPECT_FALSE(inverter.queue_solar_energy_distribution_priority("invalid"));
}

TEST(Mpi15kPhase4Test, SetterAckDefersReadbackWithoutPublishingRequestedValue) {
  Phase4Harness inverter;
  TestNumber charge, ac_charge, discharge;
  TestSelect priority;
  inverter.set_maximum_charge_current_number(&charge);
  inverter.set_maximum_ac_charge_current_number(&ac_charge);
  inverter.set_maximum_discharge_current_number(&discharge);
  priority.traits.set_options(
      {"Battery-Load-Grid", "Load-Battery-Grid", "Load-Grid-Battery"});
  inverter.set_solar_energy_distribution_priority_select(&priority);
  charge.publish_state(100.0f);

  EXPECT_TRUE(inverter.queue_maximum_charge_current(120.0f));
  EXPECT_FLOAT_EQ(charge.state, 100.0f);
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.active_command_ = CommandId::CMD_MCHGC;
  inverter.commands_[static_cast<size_t>(CommandId::CMD_MCHGC)].pending = true;
  inverter.handle_response_("^1\x0B\xC2\r");
  EXPECT_FLOAT_EQ(charge.state, 100.0f);
  EXPECT_EQ(inverter.pending_setting_command_, CommandId::CMD_COUNT);
  EXPECT_EQ(inverter.pending_setting_refresh_, CommandId::CMD_MCHGC);
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_BATS)].attempted);
  EXPECT_FALSE(
      inverter.queue_solar_energy_distribution_priority("Load-Battery-Grid"));

  inverter.setting_refresh_at_ = esphome::millis();
  inverter.process_setting_refresh_();
  inverter.poll_due_commands_();
  EXPECT_EQ(inverter.queued_command_, CommandId::CMD_BATS);
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.queued_frame_.clear();
  inverter.pending_setting_refresh_ = CommandId::CMD_COUNT;

  EXPECT_TRUE(
      inverter.queue_solar_energy_distribution_priority("Load-Battery-Grid"));
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.active_command_ = CommandId::CMD_SEP;
  inverter.commands_[static_cast<size_t>(CommandId::CMD_SEP)].pending = true;
  inverter.handle_response_("^1\x0B\xC2\r");
  EXPECT_NE(priority.current_option(), "Load-Battery-Grid");
  EXPECT_EQ(inverter.pending_setting_refresh_, CommandId::CMD_SEP);
  EXPECT_FALSE(
      inverter.commands_[static_cast<size_t>(CommandId::CMD_HECS)].attempted);
}

TEST(Mpi15kPhase4Test, NakAndTimeoutPreserveLastVerifiedSettingAndCanRetry) {
  Phase4Harness inverter;
  TestNumber charge;
  inverter.set_maximum_charge_current_number(&charge);
  charge.publish_state(100.0f);
  EXPECT_TRUE(inverter.queue_maximum_charge_current(120.0f));
  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.active_command_ = CommandId::CMD_MCHGC;
  inverter.commands_[static_cast<size_t>(CommandId::CMD_MCHGC)].pending = true;
  inverter.handle_response_("^0\x1B\xE3\r");
  EXPECT_FLOAT_EQ(charge.state, 100.0f);
  EXPECT_FALSE(inverter.commands_[static_cast<size_t>(CommandId::CMD_MCHGC)]
                   .nak_disabled);
  EXPECT_TRUE(inverter.queue_maximum_charge_current(120.0f));

  inverter.queued_command_ = CommandId::CMD_COUNT;
  inverter.active_command_ = CommandId::CMD_MCHGC;
  inverter.commands_[static_cast<size_t>(CommandId::CMD_MCHGC)].pending = true;
  inverter.command_start_millis_ = esphome::millis() - 5001;
  inverter.handle_timeout_();
  EXPECT_FLOAT_EQ(charge.state, 100.0f);
  EXPECT_FALSE(inverter.commands_[static_cast<size_t>(CommandId::CMD_MCHGC)]
                   .nak_disabled);
}

TEST(Mpi15kPhase4Test, BatsAndHecsReadbackSynchronizeWritableEntities) {
  Phase4Harness inverter;
  TestNumber charge, ac_charge, discharge;
  TestSelect priority;
  inverter.set_maximum_charge_current_number(&charge);
  inverter.set_maximum_ac_charge_current_number(&ac_charge);
  inverter.set_maximum_discharge_current_number(&discharge);
  priority.traits.set_options(
      {"Battery-Load-Grid", "Load-Battery-Grid", "Load-Grid-Battery"});
  inverter.set_solar_energy_distribution_priority_select(&priority);
  EXPECT_TRUE(inverter.parse_bats_(phase4_frame(
      "^D0762160,0584,0584,0000,060,0530,0420,0512,0420,0512,1,,,0,0480,000,"
      "0010,0175")));
  EXPECT_FLOAT_EQ(charge.state, 216.0f);
  EXPECT_FLOAT_EQ(ac_charge.state, 1.0f);
  EXPECT_FLOAT_EQ(discharge.state, 175.0f);
  EXPECT_TRUE(inverter.parse_hecs_(phase4_frame("^D01902,0,0,0,0,0,0,0,0")));
  EXPECT_EQ(priority.current_option(), "Load-Grid-Battery");
}

} // namespace esphome::mpi15k
