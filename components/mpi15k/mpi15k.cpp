#include "mpi15k.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "esphome/core/alloc_helpers.h"
#include "esphome/core/log.h"
#ifdef USE_CONTROLLER_REGISTRY
#include "esphome/core/controller_registry.h"
#endif

namespace esphome::mpi15k {

static const char *const TAG = "mpi15k";

namespace {

constexpr size_t command_index(CommandId command) {
  return static_cast<size_t>(command);
}

const char *command_name(CommandId command) {
  switch (command) {
  case CommandId::CMD_PI:
    return "PI";
  case CommandId::CMD_GS:
    return "GS";
  case CommandId::CMD_PS:
    return "PS";
  case CommandId::CMD_MOD:
    return "MOD";
  case CommandId::CMD_WS:
    return "WS";
  case CommandId::CMD_HECS:
    return "HECS";
  case CommandId::CMD_BATS:
    return "BATS";
  case CommandId::CMD_ET:
    return "ET";
  case CommandId::CMD_ED:
    return "ED";
  case CommandId::CMD_EM:
    return "EM";
  case CommandId::CMD_EY:
    return "EY";
  case CommandId::CMD_EH:
    return "EH";
  case CommandId::CMD_T:
    return "T";
  case CommandId::CMD_ID:
    return "ID";
  case CommandId::CMD_VFW:
    return "VFW";
  case CommandId::CMD_VFW2:
    return "VFW2";
  case CommandId::CMD_MD:
    return "MD";
  case CommandId::CMD_DM:
    return "DM";
  case CommandId::CMD_GPMP:
    return "GPMP";
  case CommandId::CMD_PIRI:
    return "PIRI";
  case CommandId::CMD_DI:
    return "DI";
  case CommandId::CMD_FLAG:
    return "FLAG";
  case CommandId::CMD_DAT:
    return "DAT";
  case CommandId::CMD_MCHGC:
    return "MCHGC";
  case CommandId::CMD_MUCHGC:
    return "MUCHGC";
  case CommandId::CMD_BDCM:
    return "BDCM";
  case CommandId::CMD_SEP:
    return "SEP";
  case CommandId::CMD_EDB:
    return "EDB";
  case CommandId::CMD_COUNT:
    return "";
  }
  return "";
}

bool integer_field(const std::string &field, bool optional = false) {
  if (field.empty())
    return optional;
  size_t start = (field[0] == '+' || field[0] == '-') ? 1 : 0;
  if (start == field.size())
    return false;
  for (size_t i = start; i < field.size(); i++)
    if (field[i] < '0' || field[i] > '9')
      return false;
  return true;
}

bool binary_field(const std::string &field) {
  return field == "0" || field == "1";
}

bool unsigned_field(const std::string &field, bool allow_empty = false) {
  if (field.empty())
    return allow_empty;
  for (char value : field)
    if (value < '0' || value > '9')
      return false;
  return true;
}

bool signed_field(const std::string &field, bool allow_empty = false) {
  return integer_field(field, allow_empty);
}

bool scalar_field(const std::string &field, bool is_signed,
                  bool allow_empty = false) {
  return is_signed ? signed_field(field, allow_empty)
                   : unsigned_field(field, allow_empty);
}

bool valid_datetime(const std::string &value) {
  if (value.size() != 14)
    return false;
  for (char digit : value)
    if (digit < '0' || digit > '9')
      return false;
  const unsigned year =
      static_cast<unsigned>(strtoul(value.substr(0, 4).c_str(), nullptr, 10));
  const unsigned month =
      static_cast<unsigned>(strtoul(value.substr(4, 2).c_str(), nullptr, 10));
  const unsigned day =
      static_cast<unsigned>(strtoul(value.substr(6, 2).c_str(), nullptr, 10));
  const unsigned hour =
      static_cast<unsigned>(strtoul(value.substr(8, 2).c_str(), nullptr, 10));
  const unsigned minute =
      static_cast<unsigned>(strtoul(value.substr(10, 2).c_str(), nullptr, 10));
  const unsigned second =
      static_cast<unsigned>(strtoul(value.substr(12, 2).c_str(), nullptr, 10));
  if (month < 1 || month > 12 || hour > 23 || minute > 59 || second > 60)
    return false;
  static constexpr uint8_t month_days[] = {31, 28, 31, 30, 31, 30,
                                           31, 31, 30, 31, 30, 31};
  unsigned max_day = month_days[month - 1];
  const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  if (month == 2 && leap)
    max_day = 29;
  return day >= 1 && day <= max_day;
}

CommandGroup command_group(CommandId command) {
  switch (command) {
  case CommandId::CMD_GS:
  case CommandId::CMD_PS:
  case CommandId::CMD_MOD:
  case CommandId::CMD_WS:
    return CommandGroup::LIVE;
  case CommandId::CMD_HECS:
  case CommandId::CMD_BATS:
  case CommandId::CMD_ID:
  case CommandId::CMD_VFW:
  case CommandId::CMD_VFW2:
  case CommandId::CMD_MD:
  case CommandId::CMD_DM:
  case CommandId::CMD_GPMP:
  case CommandId::CMD_PIRI:
  case CommandId::CMD_DI:
  case CommandId::CMD_FLAG:
    return CommandGroup::CONFIGURATION;
  case CommandId::CMD_ET:
  case CommandId::CMD_ED:
  case CommandId::CMD_EM:
  case CommandId::CMD_EY:
  case CommandId::CMD_EH:
    return CommandGroup::ENERGY;
  case CommandId::CMD_T:
    return CommandGroup::CONFIGURATION;
  default:
    return CommandGroup::MANUAL;
  }
}

} // namespace

void Mpi15k::setup() { ESP_LOGCONFIG(TAG, "Setting up MPI 15KW PI17m058"); }

void Mpi15k::loop() {
  this->process_read_buffer_();
  this->handle_timeout_();
  this->update_communication_();
  this->process_setting_refresh_();
  this->poll_due_commands_();

  if (this->active_command_ == CommandId::CMD_COUNT &&
      this->queued_command_ != CommandId::CMD_COUNT) {
    const CommandId command = this->queued_command_;
    const std::string frame = this->queued_frame_;
    this->queued_command_ = CommandId::CMD_COUNT;
    this->queued_frame_.clear();
    this->send_command_(command, frame);
  }
}

void Mpi15k::dump_config() {
  ESP_LOGCONFIG(TAG, "MPI 15KW:");
  ESP_LOGCONFIG(TAG, "  Live update interval: %lu ms",
                static_cast<unsigned long>(this->live_update_interval_));
  ESP_LOGCONFIG(
      TAG, "  Configuration update interval: %lu ms",
      static_cast<unsigned long>(this->configuration_update_interval_));
  ESP_LOGCONFIG(TAG, "  Energy update interval: %lu ms",
                static_cast<unsigned long>(this->energy_update_interval_));
}

void Mpi15k::enable_command(CommandId command) {
  if (command != CommandId::CMD_COUNT)
    this->commands_[command_index(command)].enabled = true;
}

bool Mpi15k::queue_time_sync() {
  if (this->time_source_ == nullptr) {
    ESP_LOGW(TAG,
             "Cannot synchronize inverter time: no time source configured");
    return false;
  }
  const auto now = this->current_time_();
  if (!now.is_valid() || now.year > 2099) {
    ESP_LOGW(TAG, "Cannot synchronize inverter time: local time is invalid or "
                  "year exceeds 2099");
    return false;
  }
  char command[32];
  snprintf(
      command, sizeof(command), "DAT%02u%02u%02u%02u%02u%02u",
      static_cast<unsigned>(now.year % 100), static_cast<unsigned>(now.month),
      static_cast<unsigned>(now.day_of_month), static_cast<unsigned>(now.hour),
      static_cast<unsigned>(now.minute), static_cast<unsigned>(now.second));
  const std::string frame = make_setter_frame(command);
  if (this->commands_[command_index(CommandId::CMD_DAT)].pending ||
      this->queued_command_ == CommandId::CMD_DAT) {
    ESP_LOGW(TAG, "A DAT time synchronization is already pending");
    return false;
  }
  if (this->pending_time_sync_) {
    ESP_LOGW(TAG, "A DAT time synchronization is already pending");
    return false;
  }
  if (this->active_command_ != CommandId::CMD_COUNT ||
      this->queued_command_ != CommandId::CMD_COUNT) {
    this->pending_time_sync_ = true;
    this->pending_time_sync_frame_ = frame;
    ESP_LOGI(TAG, "DAT time synchronization queued behind active query");
    return true;
  }
  return this->queue_command_(CommandId::CMD_DAT, frame);
}

bool Mpi15k::queue_maximum_charge_current(float amperes) {
  if (!std::isfinite(amperes) || amperes < 0.0f || amperes > 299.9f) {
    ESP_LOGW(TAG, "Maximum charge current %.1f A is outside 0.0-299.9 A",
             amperes);
    return false;
  }
  const unsigned deciamperes = static_cast<unsigned>(std::lround(amperes * 10));
  char command[16];
  snprintf(command, sizeof(command), "MCHGC%04u", deciamperes);
  return this->queue_setting_(CommandId::CMD_MCHGC, make_setter_frame(command),
                              static_cast<float>(deciamperes) / 10.0f);
}

bool Mpi15k::queue_maximum_ac_charge_current(float amperes) {
  if (!std::isfinite(amperes) || amperes < 0.0f || amperes > 299.9f) {
    ESP_LOGW(TAG, "Maximum AC charge current %.1f A is outside 0.0-299.9 A",
             amperes);
    return false;
  }
  const unsigned deciamperes = static_cast<unsigned>(std::lround(amperes * 10));
  char command[16];
  snprintf(command, sizeof(command), "MUCHGC%04u", deciamperes);
  return this->queue_setting_(CommandId::CMD_MUCHGC, make_setter_frame(command),
                              static_cast<float>(deciamperes) / 10.0f);
}

bool Mpi15k::queue_maximum_discharge_current(float amperes) {
  if (!std::isfinite(amperes) || amperes < 0.0f || amperes > 299.0f ||
      std::round(amperes) != amperes) {
    ESP_LOGW(
        TAG,
        "Maximum discharge current %.1f A must be an integer from 0 to 299 A",
        amperes);
    return false;
  }
  char command[16];
  snprintf(command, sizeof(command), "BDCM%04u",
           static_cast<unsigned>(amperes));
  return this->queue_setting_(CommandId::CMD_BDCM, make_setter_frame(command),
                              amperes);
}

bool Mpi15k::queue_ac_charge_battery_enabled(bool enabled) {
  return this->queue_setting_(CommandId::CMD_EDB,
                              make_setter_frame(enabled ? "EDB1" : "EDB0"));
}

bool Mpi15k::queue_solar_energy_distribution_priority(
    const std::string &priority) {
  static const char *const priorities[] = {
      "Battery-Load-Grid", "Load-Battery-Grid", "Load-Grid-Battery"};
  for (size_t i = 0; i < 3; ++i) {
    if (priority == priorities[i]) {
      char command[8];
      snprintf(command, sizeof(command), "SEP%02u", static_cast<unsigned>(i));
      return this->queue_setting_(CommandId::CMD_SEP,
                                  make_setter_frame(command), NAN, priority);
    }
  }
  ESP_LOGW(TAG, "Unknown solar energy distribution priority: %s",
           priority.c_str());
  return false;
}

bool Mpi15k::queue_setting_(CommandId command, const std::string &frame,
                            float requested_value,
                            const std::string &requested_option) {
  if (this->pending_setting_command_ != CommandId::CMD_COUNT ||
      this->pending_setting_refresh_ != CommandId::CMD_COUNT ||
      this->active_command_ == command || this->queued_command_ == command) {
    ESP_LOGW(TAG, "%s setting change is already pending",
             command_name(command));
    return false;
  }
  if (!this->queue_command_(command, frame)) {
    ESP_LOGW(
        TAG,
        "%s setting change could not be queued; another command is pending",
        command_name(command));
    return false;
  }
  this->pending_setting_command_ = command;
  this->pending_setting_value_ = requested_value;
  this->pending_setting_option_ = requested_option;
  return true;
}

bool Mpi15k::is_setting_command_(CommandId command) const {
  return command == CommandId::CMD_MCHGC || command == CommandId::CMD_MUCHGC ||
         command == CommandId::CMD_BDCM || command == CommandId::CMD_SEP ||
         command == CommandId::CMD_EDB;
}

void Mpi15k::acknowledge_setting_(CommandId command) {
  if (this->pending_setting_command_ != command)
    return;
  this->pending_setting_command_ = CommandId::CMD_COUNT;
  this->pending_setting_value_ = NAN;
  this->pending_setting_option_.clear();
}

void Mpi15k::request_setting_refresh_(CommandId command) {
  this->pending_setting_refresh_ = command;
  const uint32_t delay =
      (command == CommandId::CMD_SEP || command == CommandId::CMD_EDB)
          ? HECS_SETTING_SETTLE_DELAY
          : BATS_SETTING_SETTLE_DELAY;
  this->setting_refresh_at_ = millis() + delay;
  ESP_LOGI(TAG, "%s acknowledged; waiting %lu ms before readback",
           command_name(command), static_cast<unsigned long>(delay));
}

void Mpi15k::process_setting_refresh_() {
  if (this->pending_setting_refresh_ == CommandId::CMD_COUNT ||
      static_cast<int32_t>(millis() - this->setting_refresh_at_) < 0)
    return;
  const CommandId setting = this->pending_setting_refresh_;
  const CommandId refresh =
      (setting == CommandId::CMD_SEP || setting == CommandId::CMD_EDB)
          ? CommandId::CMD_HECS
          : CommandId::CMD_BATS;
  auto &state = this->commands_[command_index(refresh)];
  state.attempted = false;
  state.nak_disabled = false;
  this->next_poll_index_ = command_index(refresh);
}

void Mpi15k::complete_setting_readback_(CommandId command) {
  if (this->pending_setting_refresh_ == CommandId::CMD_COUNT)
    return;
  const CommandId expected =
      (this->pending_setting_refresh_ == CommandId::CMD_SEP ||
       this->pending_setting_refresh_ == CommandId::CMD_EDB)
          ? CommandId::CMD_HECS
          : CommandId::CMD_BATS;
  if (command != expected)
    return;
  this->pending_setting_refresh_ = CommandId::CMD_COUNT;
  this->setting_refresh_at_ = 0;
}

void Mpi15k::abandon_setting_readback_(CommandId command) {
  if (this->pending_setting_refresh_ == CommandId::CMD_COUNT)
    return;
  const CommandId expected =
      (this->pending_setting_refresh_ == CommandId::CMD_SEP ||
       this->pending_setting_refresh_ == CommandId::CMD_EDB)
          ? CommandId::CMD_HECS
          : CommandId::CMD_BATS;
  if (command == expected) {
    this->pending_setting_refresh_ = CommandId::CMD_COUNT;
    this->setting_refresh_at_ = 0;
  }
}

bool Mpi15k::configuration_refresh_deferred_(CommandId command,
                                             uint32_t now) const {
  if (this->pending_setting_refresh_ == CommandId::CMD_COUNT ||
      static_cast<int32_t>(now - this->setting_refresh_at_) >= 0)
    return false;
  const CommandId refresh =
      (this->pending_setting_refresh_ == CommandId::CMD_SEP ||
       this->pending_setting_refresh_ == CommandId::CMD_EDB)
          ? CommandId::CMD_HECS
          : CommandId::CMD_BATS;
  return command == refresh;
}

std::string Mpi15k::make_query_frame(const std::string &command) {
  char prefix[8];
  snprintf(prefix, sizeof(prefix), "^P%03u",
           static_cast<unsigned>(command.length() + 1));
  return std::string(prefix) + command + "\r";
}

std::string Mpi15k::make_energy_frame(const std::string &command) {
  char prefix[8];
  snprintf(prefix, sizeof(prefix), "^P%03u",
           static_cast<unsigned>(command.length() + 4));
  const std::string frame_without_checksum = std::string(prefix) + command;
  uint8_t checksum = 0;
  for (const char character : frame_without_checksum)
    checksum += static_cast<uint8_t>(character);

  char checksum_text[4];
  snprintf(checksum_text, sizeof(checksum_text), "%03u", checksum);
  return frame_without_checksum + checksum_text + "\r";
}

std::string Mpi15k::make_setter_frame(const std::string &command) {
  char prefix[8];
  snprintf(prefix, sizeof(prefix), "^S%03u",
           static_cast<unsigned>(command.length() + 1));
  return std::string(prefix) + command + "\r";
}

uint16_t Mpi15k::crc_xmodem(const uint8_t *data, size_t length) {
  uint16_t crc = 0;
  for (size_t i = 0; i < length; i++) {
    crc ^= static_cast<uint16_t>(data[i]) << 8;
    for (uint8_t bit = 0; bit < 8; bit++)
      crc = (crc & 0x8000U) != 0U ? static_cast<uint16_t>((crc << 1U) ^ 0x1021U)
                                  : static_cast<uint16_t>(crc << 1U);
  }
  return crc;
}

bool Mpi15k::validate_response_crc(const std::string &frame) {
  if (frame.length() < 4 || frame.back() != '\r')
    return false;

  const size_t crc_position = frame.length() - 3;
  const uint16_t expected =
      crc_xmodem(reinterpret_cast<const uint8_t *>(frame.data()), crc_position);
  return static_cast<uint8_t>(frame[crc_position]) ==
             static_cast<uint8_t>(expected >> 8U) &&
         static_cast<uint8_t>(frame[crc_position + 1]) ==
             static_cast<uint8_t>(expected & 0xFFU);
}

ResponseType Mpi15k::classify_response(const std::string &frame) {
  if (!validate_response_crc(frame))
    return ResponseType::INVALID;
  if (frame.size() == 5 && frame.rfind("^1", 0) == 0)
    return ResponseType::ACK;
  if (frame.size() == 5 && frame.rfind("^0", 0) == 0)
    return ResponseType::NAK;
  // PI17 query length conventions vary between command families, so validate
  // header structure here and let the command parser validate payload length.
  if (frame.size() >= 8 && frame.rfind("^D", 0) == 0 && frame[2] >= '0' &&
      frame[2] <= '9' && frame[3] >= '0' && frame[3] <= '9' &&
      frame[4] >= '0' && frame[4] <= '9')
    return ResponseType::DATA;
  return ResponseType::INVALID;
}

void Mpi15k::poll_due_commands_() {
  if (this->active_command_ != CommandId::CMD_COUNT ||
      this->queued_command_ != CommandId::CMD_COUNT)
    return;

  const uint32_t now = millis();
  const size_t count = command_index(CommandId::CMD_COUNT);
  if (this->pending_time_sync_) {
    size_t first_due_distance = count;
    for (size_t offset = 0; offset < count; ++offset) {
      const size_t index = (this->next_poll_index_ + offset) % count;
      const auto candidate = static_cast<CommandId>(index);
      const auto &state = this->commands_[index];
      if (state.enabled && !state.nak_disabled &&
          this->command_due_(candidate, now) &&
          !this->build_frame_(candidate).empty()) {
        first_due_distance = offset;
        break;
      }
    }
    const size_t dat_index = command_index(CommandId::CMD_DAT);
    const size_t dat_distance =
        (dat_index + count - this->next_poll_index_) % count;
    if (first_due_distance == count || dat_distance <= first_due_distance) {
      if (this->queue_command_(CommandId::CMD_DAT,
                               this->pending_time_sync_frame_)) {
        this->pending_time_sync_ = false;
        this->pending_time_sync_frame_.clear();
        return;
      }
    }
  }
  for (size_t offset = 0; offset < count; ++offset) {
    const size_t i = (this->next_poll_index_ + offset) % count;
    const auto command = static_cast<CommandId>(i);
    auto &state = this->commands_[i];
    if (!state.enabled || state.nak_disabled ||
        this->configuration_refresh_deferred_(command, now) ||
        !this->command_due_(command, now))
      continue;

    const std::string frame = this->build_frame_(command);
    if (!frame.empty() && this->queue_command_(command, frame)) {
      this->next_poll_index_ = (i + 1) % count;
      return;
    }
  }
}

void Mpi15k::process_read_buffer_() {
  if (this->active_command_ == CommandId::CMD_COUNT)
    return;

  while (this->available()) {
    uint8_t byte;
    if (!this->read_byte(&byte))
      return;
    if (this->read_pos_ >= this->read_buffer_.size() - 1) {
      ESP_LOGW(TAG, "%s response exceeds %u bytes",
               command_name(this->active_command_),
               static_cast<unsigned>(this->read_buffer_.size()));
      this->mark_command_failed_(this->active_command_, false);
      this->active_command_ = CommandId::CMD_COUNT;
      this->read_pos_ = 0;
      return;
    }
    this->read_buffer_[this->read_pos_++] = byte;
    if (byte == '\r') {
      this->handle_response_(
          std::string(reinterpret_cast<const char *>(this->read_buffer_.data()),
                      this->read_pos_));
      this->read_pos_ = 0;
      return;
    }
  }
}

void Mpi15k::handle_response_(const std::string &frame) {
  const CommandId command = this->active_command_;
  this->active_command_ = CommandId::CMD_COUNT;
  const ResponseType type = classify_response(frame);
  const bool valid_live_data_crc =
      type == ResponseType::INVALID && command == CommandId::CMD_HECS &&
      frame.rfind("^D", 0) == 0 && frame.size() >= 8 &&
      this->response_payload_valid_(command, frame);
  if (type == ResponseType::INVALID && !valid_live_data_crc) {
    ESP_LOGW(TAG, "%s response has invalid PI17 CRC or unexpected header: %s",
             command_name(command),
             format_hex_pretty(frame, ' ', false).c_str());
    this->mark_command_failed_(command, false);
    return;
  }
  if (((command == CommandId::CMD_DAT || this->is_setting_command_(command)) &&
       type == ResponseType::DATA) ||
      (command != CommandId::CMD_DAT && !this->is_setting_command_(command) &&
       type == ResponseType::ACK)) {
    ESP_LOGW(TAG, "%s response has unexpected PI17 header: %s",
             command_name(command),
             format_hex_pretty(frame, ' ', false).c_str());
    this->mark_command_failed_(command, false);
    return;
  }
  if (valid_live_data_crc) {
    ESP_LOGW(TAG,
             "%s response has a one-byte CRC mismatch; accepting its valid "
             "PI17 payload: %s",
             command_name(command),
             format_hex_pretty(frame, ' ', false).c_str());
  }

  if ((type == ResponseType::DATA || valid_live_data_crc) &&
      !this->response_payload_valid_(command, frame)) {
    ESP_LOGW(TAG, "%s response has malformed payload: %s",
             command_name(command),
             format_hex_pretty(frame, ' ', false).c_str());
    this->mark_command_failed_(command, false);
    return;
  }

  auto &state = this->commands_[command_index(command)];
  state.pending = false;
  if (type == ResponseType::NAK) {
    this->mark_valid_response_();
    if (this->is_setting_command_(command)) {
      ESP_LOGW(TAG, "%s setting change was rejected by inverter",
               command_name(command));
      this->mark_command_failed_(command, false);
    } else {
      ESP_LOGW(TAG, "%s returned NAK; disabled until restart",
               command_name(command));
      this->mark_command_failed_(command, true);
    }
    return;
  }
  if (type == ResponseType::ACK) {
    this->mark_valid_response_();
    state.last_success = millis();
    if (this->is_setting_command_(command)) {
      this->acknowledge_setting_(command);
      this->request_setting_refresh_(command);
    }
    ESP_LOGI(TAG, "%s acknowledged by inverter", command_name(command));
    return;
  }
  ESP_LOGD(TAG, "Received %s response (%u bytes)", command_name(command),
           static_cast<unsigned>(frame.size()));
  bool parsed = true;
  switch (command) {
  case CommandId::CMD_GS:
    parsed = this->parse_gs_(frame);
    break;
  case CommandId::CMD_PS:
    parsed = this->parse_ps_(frame);
    break;
  case CommandId::CMD_MOD:
    parsed = this->parse_mod_(frame);
    break;
  case CommandId::CMD_WS:
    parsed = this->parse_ws_(frame);
    break;
  case CommandId::CMD_HECS:
    parsed = this->parse_hecs_(frame);
    break;
  case CommandId::CMD_BATS:
    parsed = this->parse_bats_(frame);
    break;
  case CommandId::CMD_ET:
  case CommandId::CMD_ED:
  case CommandId::CMD_EM:
  case CommandId::CMD_EY:
  case CommandId::CMD_EH:
    parsed = this->parse_energy_(command, frame);
    break;
  case CommandId::CMD_ID:
  case CommandId::CMD_VFW:
  case CommandId::CMD_VFW2:
  case CommandId::CMD_MD:
  case CommandId::CMD_DM:
    parsed = this->parse_identity_(command, frame);
    break;
  case CommandId::CMD_GPMP:
    parsed = this->parse_energy_(command, frame);
    break;
  case CommandId::CMD_PIRI:
  case CommandId::CMD_DI:
  case CommandId::CMD_FLAG:
    parsed = this->parse_rated_defaults_(command, frame);
    break;
  case CommandId::CMD_T:
    parsed = this->parse_time_(frame);
    break;
  default:
    break;
  }
  if (parsed) {
    this->mark_valid_response_();
    state.last_success = millis();
    this->complete_setting_readback_(command);
  } else {
    ESP_LOGW(TAG, "%s response payload rejected", command_name(command));
    this->mark_command_failed_(command, false);
  }
}

void Mpi15k::handle_timeout_() {
  if (this->active_command_ == CommandId::CMD_COUNT ||
      millis() - this->command_start_millis_ <= COMMAND_TIMEOUT)
    return;
  ESP_LOGW(TAG, "%s response timeout", command_name(this->active_command_));
  this->mark_command_failed_(this->active_command_, false);
  this->active_command_ = CommandId::CMD_COUNT;
  this->read_pos_ = 0;
}

void Mpi15k::send_command_(CommandId command, const std::string &frame) {
  this->flush();
  this->write_array(reinterpret_cast<const uint8_t *>(frame.data()),
                    frame.length());
  this->active_command_ = command;
  this->command_start_millis_ = millis();
  auto &state = this->commands_[command_index(command)];
  state.pending = true;
  state.last_attempt = this->command_start_millis_;
  state.attempted = true;
  ESP_LOGD(TAG, "Sending PI17 %s: %s", command_name(command), frame.c_str());
}

bool Mpi15k::queue_command_(CommandId command, const std::string &frame) {
  if (this->queued_command_ != CommandId::CMD_COUNT)
    return false;
  this->queued_command_ = command;
  this->queued_frame_ = frame;
  return true;
}

bool Mpi15k::command_due_(CommandId command, uint32_t now) const {
  uint32_t interval = 0;
  switch (command_group(command)) {
  case CommandGroup::LIVE:
    interval = this->live_update_interval_;
    break;
  case CommandGroup::CONFIGURATION:
    interval = this->configuration_update_interval_;
    break;
  case CommandGroup::ENERGY:
    interval = this->energy_update_interval_;
    break;
  default:
    return false;
  }
  const auto &state = this->commands_[command_index(command)];
  return !state.attempted || now - state.last_attempt >= interval;
}

std::string Mpi15k::build_frame_(CommandId command) const {
  if (command == CommandId::CMD_ED || command == CommandId::CMD_EM ||
      command == CommandId::CMD_EY || command == CommandId::CMD_EH) {
    const std::string query = this->date_energy_command_(command);
    return query.empty() ? "" : make_energy_frame(query);
  }
  return make_query_frame(command_name(command));
}

std::string Mpi15k::date_energy_command_(CommandId command) const {
  const auto now = this->current_time_();
  if (!now.is_valid() || now.year > 9999)
    return "";

  char query[16];
  switch (command) {
  case CommandId::CMD_ED:
    snprintf(query, sizeof(query), "ED%04d%02d%02d", now.year, now.month,
             now.day_of_month);
    break;
  // Match the established mpp-solar publishing workflow: EM requests the
  // previous completed calendar month, with year rollover in January.
  case CommandId::CMD_EM: {
    int year = now.year;
    int month = now.month - 1;
    if (month == 0) {
      month = 12;
      --year;
    }
    snprintf(query, sizeof(query), "EM%04d%02d", year, month);
    break;
  }
  case CommandId::CMD_EY:
    snprintf(query, sizeof(query), "EY%04d", now.year);
    break;
  case CommandId::CMD_EH: {
    const auto then = ESPTime::from_epoch_local(now.timestamp - 3600);
    snprintf(query, sizeof(query), "EH%04d%02d%02d%02d", then.year, then.month,
             then.day_of_month, then.hour);
    break;
  }
  default:
    return "";
  }
  return query;
}

void Mpi15k::mark_command_failed_(CommandId command, bool nak) {
  auto &state = this->commands_[command_index(command)];
  state.pending = false;
  if (this->is_setting_command_(command) &&
      this->pending_setting_command_ == command) {
    this->pending_setting_command_ = CommandId::CMD_COUNT;
    this->pending_setting_value_ = NAN;
    this->pending_setting_option_.clear();
  }
  this->abandon_setting_readback_(command);
  if (nak)
    state.nak_disabled = true;
  if (command_group(command) == CommandGroup::LIVE)
    this->invalidate_live_command_(command);
  else if (nak)
    this->invalidate_nonlive_command_(command);
}

void Mpi15k::mark_valid_response_() {
  this->last_valid_response_ = millis();
  if (this->communication_ != nullptr && !this->communication_state_) {
    this->communication_state_ = true;
    this->communication_->publish_state(true);
  }
}

bool Mpi15k::response_payload_valid_(CommandId command,
                                     const std::string &frame) const {
  const auto fields = split_payload_(frame);
  if (fields.empty() || (fields.size() == 1 && fields[0].empty()))
    return false;
  switch (command) {
  case CommandId::CMD_GS: {
    if (fields.size() != 25)
      return false;
    for (size_t i = 0; i < 24; ++i) {
      const bool signed_value = i == 6;
      const bool allow_empty = i >= 18 && i <= 20;
      if (!scalar_field(fields[i], signed_value, allow_empty))
        return false;
    }
    return binary_field(fields[24]);
  }
  case CommandId::CMD_PS: {
    if (fields.size() != 22)
      return false;
    for (size_t i = 0; i < 16; ++i) {
      const bool signed_value = i >= 3 && i <= 6;
      const bool allow_empty = i == 2 || (i >= 7 && i <= 10);
      if (!scalar_field(fields[i], signed_value, allow_empty))
        return false;
    }
    for (size_t i = 16; i < 19; ++i)
      if (!binary_field(fields[i]))
        return false;
    for (size_t i = 19; i < 22; ++i)
      if (!unsigned_field(fields[i]) ||
          strtoul(fields[i].c_str(), nullptr, 10) > 2)
        return false;
    return true;
  }
  case CommandId::CMD_MOD:
    return fields.size() == 1 && fields[0].size() == 2 && fields[0][0] == '0' &&
           fields[0][1] >= '0' && fields[0][1] <= '6';
  case CommandId::CMD_WS: {
    // PI17 firmware variants return either 22 flags plus a trailing comma, or
    // 23 flags with no trailing comma.
    if (fields.size() != 23)
      return false;
    const size_t flag_count = fields.back().empty() ? 22 : 23;
    for (size_t i = 0; i < flag_count; ++i)
      if (!binary_field(fields[i]))
        return false;
    return true;
  }
  case CommandId::CMD_BATS:
    return this->validate_bats_fields_(fields);
  case CommandId::CMD_HECS:
    return this->validate_hecs_fields_(fields);
  case CommandId::CMD_ET:
  case CommandId::CMD_ED:
  case CommandId::CMD_EM:
  case CommandId::CMD_EY:
  case CommandId::CMD_EH:
  case CommandId::CMD_GPMP:
    return this->validate_energy_fields_(fields);
  case CommandId::CMD_ID:
    return fields.size() == 1 && fields[0].size() == 22 &&
           unsigned_field(fields[0]);
  case CommandId::CMD_VFW:
    return fields.size() == 1 && fields[0].rfind("VERFW:", 0) == 0 &&
           fields[0].size() == 14;
  case CommandId::CMD_VFW2:
    return fields.size() == 1 && fields[0].rfind("VERFW2:", 0) == 0 &&
           fields[0].size() == 15;
  case CommandId::CMD_MD: {
    if (fields.size() != 9)
      return false;
    for (const auto &field : fields)
      if (!unsigned_field(field))
        return false;
    return true;
  }
  case CommandId::CMD_DM:
    return fields.size() == 1 && fields[0].size() == 3 &&
           unsigned_field(fields[0]);
  case CommandId::CMD_PIRI:
    if (fields.size() != 11 && fields.size() != 15)
      return false;
    for (const auto &field : fields)
      if (field.size() > 8 || !unsigned_field(field))
        return false;
    return binary_field(fields[9]) && binary_field(fields[10]);
  case CommandId::CMD_DI:
    if (fields.size() != 25)
      return false;
    for (const auto &field : fields)
      if (field.size() > 8 || !unsigned_field(field))
        return false;
    return true;
  case CommandId::CMD_FLAG:
    if (fields.size() != 21)
      return false;
    for (const auto &field : fields)
      if (!binary_field(field))
        return false;
    return true;
  case CommandId::CMD_T:
    return fields.size() == 1 && valid_datetime(fields[0]);
  default:
    return false;
  }
}

bool Mpi15k::validate_bats_fields_(
    const std::vector<std::string> &fields) const {
  if (fields.size() != 18 && fields.size() != 23)
    return false;
  if (fields.size() == 18 && !unsigned_field(fields[17], true))
    return false;
  for (size_t i = 0; i < fields.size(); ++i) {
    if (i == 11 || i == 12)
      continue;
    if (!unsigned_field(fields[i], i >= 18))
      return false;
  }
  return (fields[10] == "0" || fields[10] == "1") && binary_field(fields[13]);
}

bool Mpi15k::validate_hecs_fields_(
    const std::vector<std::string> &fields) const {
  if (fields.size() != 9 || fields[0].size() != 2 || fields[0][0] != '0' ||
      fields[0][1] < '0' || fields[0][1] > '2')
    return false;
  for (size_t i = 1; i < 9; ++i)
    if (!binary_field(fields[i]))
      return false;
  return true;
}

bool Mpi15k::validate_energy_fields_(
    const std::vector<std::string> &fields) const {
  return fields.size() == 1 && unsigned_field(fields[0]);
}

ESPTime Mpi15k::current_time_() const {
  if (this->time_source_ == nullptr)
    return {};
  return this->time_source_->now();
}

std::vector<std::string> Mpi15k::split_payload_(const std::string &frame) {
  std::vector<std::string> values;
  if (frame.size() < 8 || frame.rfind("^D", 0) != 0)
    return values;
  if (frame[2] < '0' || frame[2] > '9' || frame[3] < '0' || frame[3] > '9' ||
      frame[4] < '0' || frame[4] > '9')
    return values;
  std::string payload = frame.substr(5, frame.length() - 8);
  for (char &character : payload) {
    if (character == ' ')
      character = ',';
  }
  size_t start = 0;
  while (start <= payload.size()) {
    const size_t end = payload.find(',', start);
    values.push_back(payload.substr(start, end - start));
    if (end == std::string::npos)
      break;
    start = end + 1;
  }
  return values;
}

void Mpi15k::publish_number_(sensor::Sensor *entity, const std::string &value,
                             float scale) {
  if (entity == nullptr)
    return;
  if (!integer_field(value)) {
    entity->publish_state(NAN);
    return;
  }
  char *end = nullptr;
  const long parsed = strtol(value.c_str(), &end, 10);
  entity->publish_state(end == value.c_str() || *end != '\0'
                            ? NAN
                            : static_cast<float>(parsed) * scale);
}

void Mpi15k::publish_setting_number_(number::Number *entity,
                                     const std::string &value, float scale) {
  if (entity == nullptr)
    return;
  if (!integer_field(value)) {
    entity->publish_state(NAN);
    return;
  }
  char *end = nullptr;
  const long parsed = strtol(value.c_str(), &end, 10);
  entity->publish_state(end == value.c_str() || *end != '\0'
                            ? NAN
                            : static_cast<float>(parsed) * scale);
}

void Mpi15k::publish_bool_(binary_sensor::BinarySensor *entity,
                           const std::string &value) {
  if (entity == nullptr)
    return;
  if (value == "0" || value == "1")
    entity->publish_state(value == "1");
  else
    entity->invalidate_state();
}

bool Mpi15k::parse_gs_(const std::string &frame) {
  if (!this->response_payload_valid_(CommandId::CMD_GS, frame))
    return false;
  const auto fields = split_payload_(frame);
  if (this->last_gs_response_ != nullptr)
    this->last_gs_response_->publish_state(frame.substr(0, frame.length() - 3));
  sensor::Sensor *const sensors[] = {this->pv_voltage_1_,
                                     this->pv_voltage_2_,
                                     this->pv_current_1_,
                                     this->pv_current_2_,
                                     this->battery_voltage_,
                                     this->battery_capacity_,
                                     this->battery_current_,
                                     this->ac_input_voltage_r_,
                                     this->ac_input_voltage_s_,
                                     this->ac_input_voltage_t_,
                                     this->ac_input_frequency_,
                                     this->ac_input_current_r_,
                                     this->ac_input_current_s_,
                                     this->ac_input_current_t_,
                                     this->ac_output_voltage_r_,
                                     this->ac_output_voltage_s_,
                                     this->ac_output_voltage_t_,
                                     this->ac_output_frequency_,
                                     this->ac_output_current_r_,
                                     this->ac_output_current_s_,
                                     this->ac_output_current_t_,
                                     this->internal_temperature_,
                                     this->component_max_temperature_,
                                     this->external_battery_temperature_};
  const float scales[] = {0.1f, 0.1f,  0.01f, 0.01f, 0.1f, 1.0f, 0.1f, 0.1f,
                          0.1f, 0.1f,  0.01f, 0.1f,  0.1f, 0.1f, 0.1f, 0.1f,
                          0.1f, 0.01f, 0.1f,  0.1f,  0.1f, 1.0f, 1.0f, 1.0f};
  for (size_t i = 0; i < 24; i++)
    publish_number_(sensors[i], fields[i], scales[i]);
  publish_bool_(this->setting_changed_, fields[24]);
  return true;
}

bool Mpi15k::parse_ps_(const std::string &frame) {
  if (!this->response_payload_valid_(CommandId::CMD_PS, frame))
    return false;
  const auto fields = split_payload_(frame);
  if (this->last_ps_response_ != nullptr)
    this->last_ps_response_->publish_state(frame.substr(0, frame.length() - 3));
  sensor::Sensor *const sensors[] = {this->solar_input_power_1_,
                                     this->solar_input_power_2_,
                                     this->battery_power_,
                                     this->ac_input_active_power_r_,
                                     this->ac_input_active_power_s_,
                                     this->ac_input_active_power_t_,
                                     this->ac_input_total_active_power_,
                                     this->ac_output_active_power_r_,
                                     this->ac_output_active_power_s_,
                                     this->ac_output_active_power_t_,
                                     this->ac_output_total_active_power_,
                                     this->ac_output_apparent_power_r_,
                                     this->ac_output_apparent_power_s_,
                                     this->ac_output_apparent_power_t_,
                                     this->ac_output_total_apparent_power_,
                                     this->ac_output_power_percentage_};
  for (size_t i = 0; i < 16; i++)
    publish_number_(sensors[i], fields[i]);
  publish_bool_(this->ac_output_connected_, fields[16]);
  publish_bool_(this->solar_input_1_working_, fields[17]);
  publish_bool_(this->solar_input_2_working_, fields[18]);
  const char *battery_directions[] = {"Idle", "Charging", "Discharging"};
  const char *dc_ac_directions[] = {"Idle", "AC to DC", "DC to AC"};
  const char *line_directions[] = {"Idle", "Input", "Output"};
  if (this->battery_power_direction_ != nullptr)
    this->battery_power_direction_->publish_state(
        battery_directions[fields[19][0] - '0']);
  if (this->dc_ac_power_direction_ != nullptr)
    this->dc_ac_power_direction_->publish_state(
        dc_ac_directions[fields[20][0] - '0']);
  if (this->line_power_direction_ != nullptr)
    this->line_power_direction_->publish_state(
        line_directions[fields[21][0] - '0']);
  return true;
}

bool Mpi15k::parse_mod_(const std::string &frame) {
  if (!this->response_payload_valid_(CommandId::CMD_MOD, frame))
    return false;
  const auto fields = split_payload_(frame);
  if (this->last_mod_response_ != nullptr)
    this->last_mod_response_->publish_state(
        frame.substr(0, frame.length() - 3));
  const char *modes[] = {"Power on mode", "Standby mode",
                         "Bypass mode",   "Battery mode",
                         "Fault mode",    "Hybrid mode (Line mode, Grid mode)",
                         "Charge mode"};
  if (this->operating_mode_ != nullptr)
    this->operating_mode_->publish_state(modes[fields[0][1] - '0']);
  return true;
}

bool Mpi15k::parse_ws_(const std::string &frame) {
  if (!this->response_payload_valid_(CommandId::CMD_WS, frame))
    return false;
  const auto fields = split_payload_(frame);
  if (this->last_ws_response_ != nullptr)
    this->last_ws_response_->publish_state(frame.substr(0, frame.length() - 3));
  binary_sensor::BinarySensor *const warnings[] = {
      this->warning_solar_input_1_loss_,
      this->warning_solar_input_2_loss_,
      this->warning_solar_input_1_voltage_high_,
      this->warning_solar_input_2_voltage_high_,
      this->warning_battery_under_voltage_,
      this->warning_battery_low_voltage_,
      this->warning_battery_disconnected_,
      this->warning_battery_over_voltage_,
      this->warning_battery_low_hybrid_,
      this->warning_grid_voltage_high_loss_,
      this->warning_grid_voltage_low_loss_,
      this->warning_grid_frequency_high_loss_,
      this->warning_grid_frequency_low_loss_,
      this->warning_ac_input_average_voltage_over_,
      this->warning_ac_input_voltage_loss_,
      this->warning_ac_input_frequency_loss_,
      this->warning_ac_input_island_,
      this->warning_ac_input_phase_dislocation_,
      this->warning_over_temperature_,
      this->warning_overload_,
      this->warning_emergency_power_off_,
      this->warning_ac_input_wave_loss_};
  for (size_t i = 0; i < 22; i++)
    publish_bool_(warnings[i], fields[i]);
  return true;
}

bool Mpi15k::parse_bats_(const std::string &frame) {
  if (!this->response_payload_valid_(CommandId::CMD_BATS, frame))
    return false;
  const auto fields = split_payload_(frame);
  if (this->last_bats_response_ != nullptr)
    this->last_bats_response_->publish_state(frame.substr(0, frame.size() - 3));
  sensor::Sensor *const numeric[] = {
      this->battery_maximum_charge_current_,
      this->battery_constant_charge_voltage_,
      this->battery_floating_charge_voltage_,
      this->battery_stop_charger_current_,
      this->battery_keep_charged_minutes_,
      this->battery_recover_charge_voltage_,
      this->battery_under_voltage_,
      this->battery_under_voltage_release_,
      this->battery_weak_voltage_hybrid_,
      this->battery_weak_voltage_release_hybrid_};
  for (size_t i = 0; i < 10; ++i)
    publish_number_(numeric[i], fields[i], i == 4 ? 1.0f : 0.1f);
  if (this->battery_type_ != nullptr) {
    if (fields[10] == "0")
      this->battery_type_->publish_state("Ordinary");
    else if (fields[10] == "1")
      this->battery_type_->publish_state("Li-Fe");
    else
      invalidate_text_(this->battery_type_);
  }
  publish_bool_(this->ac_charger_keep_battery_voltage_enabled_, fields[13]);
  publish_number_(this->ac_charger_keep_battery_voltage_, fields[14], 0.1f);
  publish_number_(this->battery_temperature_compensation_, fields[15], 0.1f);
  publish_number_(this->max_ac_charging_current_, fields[16], 0.1f);
  publish_number_(this->battery_discharge_max_current_hybrid_, fields[17]);
  publish_setting_number_(this->maximum_charge_current_number_, fields[0],
                          0.1f);
  publish_setting_number_(this->maximum_ac_charge_current_number_, fields[16],
                          0.1f);
  publish_setting_number_(this->maximum_discharge_current_number_, fields[17]);
  sensor::Sensor *const soc[] = {
      this->battery_under_soc_, this->battery_under_back_soc_,
      this->battery_weak_soc_hybrid_, this->battery_weak_back_soc_hybrid_,
      this->battery_unknown_field_23_};
  for (size_t i = 0; i < 5; ++i)
    publish_number_(soc[i], fields.size() == 23 ? fields[18 + i] : "");
  return true;
}

bool Mpi15k::parse_hecs_(const std::string &frame) {
  if (!this->response_payload_valid_(CommandId::CMD_HECS, frame))
    return false;
  const auto fields = split_payload_(frame);
  if (this->last_hecs_response_ != nullptr)
    this->last_hecs_response_->publish_state(frame.substr(0, frame.size() - 3));
  const char *priorities[] = {"Battery-Load-Grid", "Load-Battery-Grid",
                              "Load-Grid-Battery"};
  if (fields[0].size() == 2 && fields[0][0] == '0' && fields[0][1] >= '0' &&
      fields[0][1] <= '2') {
    const char *priority = priorities[fields[0][1] - '0'];
    if (this->solar_energy_distribution_priority_ != nullptr)
      this->solar_energy_distribution_priority_->publish_state(priority);
    if (this->solar_energy_distribution_priority_select_ != nullptr)
      this->solar_energy_distribution_priority_select_->publish_state(priority);
  } else {
    invalidate_text_(this->solar_energy_distribution_priority_);
  }
  binary_sensor::BinarySensor *const flags[] = {
      this->solar_charge_battery_enabled_,
      this->ac_charge_battery_enabled_,
      this->feed_power_to_utility_enabled_,
      this->battery_discharge_to_loads_solar_normal_enabled_,
      this->battery_discharge_to_loads_solar_loss_enabled_,
      this->battery_discharge_to_grid_solar_normal_enabled_,
      this->battery_discharge_to_grid_solar_loss_enabled_};
  for (size_t i = 0; i < 7; ++i)
    publish_bool_(flags[i], fields[i + 1]);
  if (this->ac_charge_battery_enabled_switch_ != nullptr)
    this->ac_charge_battery_enabled_switch_->publish_state(fields[2] == "1");
  return true;
}

bool Mpi15k::parse_energy_(CommandId command, const std::string &frame) {
  if (!this->response_payload_valid_(command, frame))
    return false;
  const auto fields = split_payload_(frame);
  sensor::Sensor *entity = nullptr;
  text_sensor::TextSensor *raw = nullptr;
  switch (command) {
  case CommandId::CMD_ET:
    entity = this->generated_energy_total_;
    raw = this->last_et_response_;
    break;
  case CommandId::CMD_ED:
    entity = this->generated_energy_today_;
    raw = this->last_ed_response_;
    break;
  case CommandId::CMD_EM:
    entity = this->generated_energy_month_;
    raw = this->last_em_response_;
    break;
  case CommandId::CMD_EY:
    entity = this->generated_energy_year_;
    raw = this->last_ey_response_;
    break;
  case CommandId::CMD_EH:
    entity = this->generated_energy_last_completed_hour_;
    break;
  case CommandId::CMD_GPMP:
    entity = this->maximum_feed_in_power_;
    break;
  default:
    return false;
  }
  if (raw != nullptr)
    raw->publish_state(frame.substr(0, frame.size() - 3));
  publish_number_(entity, fields[0]);
  return true;
}

bool Mpi15k::parse_identity_(CommandId command, const std::string &frame) {
  if (!this->response_payload_valid_(command, frame))
    return false;
  const auto fields = split_payload_(frame);
  const std::string &value = fields[0];
  switch (command) {
  case CommandId::CMD_ID:
    if (this->inverter_serial_number_ != nullptr)
      this->inverter_serial_number_->publish_state(value);
    break;
  case CommandId::CMD_VFW:
    if (this->inverter_firmware_version_ != nullptr)
      this->inverter_firmware_version_->publish_state(value.substr(6));
    break;
  case CommandId::CMD_VFW2:
    if (this->inverter_firmware_version_2_ != nullptr)
      this->inverter_firmware_version_2_->publish_state(value.substr(7));
    break;
  case CommandId::CMD_MD: {
    static constexpr const char *MODELS[] = {
        "Infini-Solar 10KW/3P",        "Infini-Solar 15KW/3P",
        "Infini-Solar 15KW/3P-custom", "Infini-Solar WP (12K/15K)",
        "Infini-Solar WP 30KW/3P",     "Infini-Solar WP LV 6KW/2P",
        "Infini-Solar WP TWIN"};
    if (this->inverter_model_ != nullptr) {
      const unsigned model =
          static_cast<unsigned>(strtoul(value.c_str(), nullptr, 10));
      if (model < (sizeof(MODELS) / sizeof(MODELS[0])))
        this->inverter_model_->publish_state(MODELS[model]);
      else
        this->inverter_model_->publish_state("Unknown model " + value);
    }
    break;
  }
  case CommandId::CMD_DM:
    if (this->inverter_model_code_ != nullptr)
      this->inverter_model_code_->publish_state(value);
    break;
  default:
    return false;
  }
  return true;
}

bool Mpi15k::parse_rated_defaults_(CommandId command,
                                   const std::string &frame) {
  if (!this->response_payload_valid_(command, frame))
    return false;
  const auto fields = split_payload_(frame);
  if (command == CommandId::CMD_FLAG) {
    if (this->last_flag_response_ != nullptr)
      this->last_flag_response_->publish_state(
          frame.substr(0, frame.size() - 3));
    return true;
  }
  if (command == CommandId::CMD_PIRI) {
    sensor::Sensor *const values[] = {
        this->rated_ac_input_voltage_,  this->rated_ac_input_frequency_,
        this->rated_ac_input_current_,  this->rated_ac_output_voltage_,
        this->rated_ac_output_current_, this->rated_mppt_current_per_string_,
        this->rated_battery_voltage_,   this->rated_mppt_tracker_count_};
    for (size_t i = 0; i < 8; ++i)
      publish_number_(values[i], fields[i], i == 7 ? 1.0f : 0.1f);
    if (this->rated_machine_type_ != nullptr) {
      const std::string &type = fields[8];
      this->rated_machine_type_->publish_state(type == "00"   ? "Grid"
                                               : type == "01" ? "Off-grid"
                                               : type == "10"
                                                   ? "Hybrid"
                                                   : "Unknown " + type);
    }
    if (this->rated_topology_ != nullptr)
      this->rated_topology_->publish_state(fields[9] == "0" ? "Transformerless"
                                                            : "Transformer");
    if (this->rated_parallel_output_ != nullptr)
      this->rated_parallel_output_->publish_state(
          fields[10] == "0" ? "Disabled" : "Enabled");
    return true;
  }
  if (command != CommandId::CMD_DI)
    return false;
  sensor::Sensor *const values[] = {
      this->default_feed_ac_high_voltage_,
      this->default_feed_ac_low_voltage_,
      this->default_feed_ac_high_frequency_,
      this->default_feed_ac_low_frequency_,
      this->default_mppt_high_voltage_,
      this->default_mppt_low_voltage_,
      this->default_solar_high_voltage_,
      this->default_solar_low_voltage_,
      this->default_solar_high_average_voltage_,
      this->default_lcd_sleep_seconds_,
      this->default_battery_maximum_charge_current_,
      this->default_battery_constant_charge_voltage_,
      this->default_battery_float_charge_voltage_,
      this->default_feed_power_wait_seconds_,
      nullptr,
      nullptr,
      nullptr,
      nullptr,
      this->default_battery_under_voltage_,
      this->default_battery_under_back_voltage_,
      this->default_battery_weak_voltage_hybrid_,
      this->default_battery_weak_back_voltage_hybrid_,
      this->default_battery_stop_charge_current_,
      nullptr,
      this->default_battery_recover_charge_voltage_};
  for (size_t i = 0; i < 25; ++i) {
    const float scale = i == 2 || i == 3 ? 0.01f
                        : i == 9         ? 30.0f
                        : i == 13        ? 1.0f
                                         : 0.1f;
    publish_number_(values[i], fields[i], scale);
  }
  return true;
}

bool Mpi15k::parse_time_(const std::string &frame) {
  if (!this->response_payload_valid_(CommandId::CMD_T, frame))
    return false;
  const auto fields = split_payload_(frame);
  if (this->last_t_response_ != nullptr)
    this->last_t_response_->publish_state(frame.substr(0, frame.size() - 3));
  if (this->inverter_datetime_ != nullptr)
    this->inverter_datetime_->publish_state(fields[0]);
  return true;
}

void Mpi15k::invalidate_nonlive_command_(CommandId command) {
  if (command == CommandId::CMD_BATS) {
    sensor::Sensor *const values[] = {
        this->battery_maximum_charge_current_,
        this->battery_constant_charge_voltage_,
        this->battery_floating_charge_voltage_,
        this->battery_stop_charger_current_,
        this->battery_keep_charged_minutes_,
        this->battery_recover_charge_voltage_,
        this->battery_under_voltage_,
        this->battery_under_voltage_release_,
        this->battery_weak_voltage_hybrid_,
        this->battery_weak_voltage_release_hybrid_,
        this->ac_charger_keep_battery_voltage_,
        this->battery_temperature_compensation_,
        this->max_ac_charging_current_,
        this->battery_discharge_max_current_hybrid_,
        this->battery_under_soc_,
        this->battery_under_back_soc_,
        this->battery_weak_soc_hybrid_,
        this->battery_weak_back_soc_hybrid_,
        this->battery_unknown_field_23_};
    for (auto *value : values)
      if (value != nullptr)
        value->publish_state(NAN);
    if (this->ac_charger_keep_battery_voltage_enabled_ != nullptr)
      this->ac_charger_keep_battery_voltage_enabled_->invalidate_state();
    invalidate_text_(this->battery_type_);
  } else if (command == CommandId::CMD_HECS) {
    binary_sensor::BinarySensor *const flags[] = {
        this->solar_charge_battery_enabled_,
        this->ac_charge_battery_enabled_,
        this->feed_power_to_utility_enabled_,
        this->battery_discharge_to_loads_solar_normal_enabled_,
        this->battery_discharge_to_loads_solar_loss_enabled_,
        this->battery_discharge_to_grid_solar_normal_enabled_,
        this->battery_discharge_to_grid_solar_loss_enabled_};
    for (auto *flag : flags)
      if (flag != nullptr)
        flag->invalidate_state();
    invalidate_text_(this->solar_energy_distribution_priority_);
  } else if (command == CommandId::CMD_PIRI || command == CommandId::CMD_DI) {
    sensor::Sensor *const rated[] = {
        this->rated_ac_input_voltage_,  this->rated_ac_input_frequency_,
        this->rated_ac_input_current_,  this->rated_ac_output_voltage_,
        this->rated_ac_output_current_, this->rated_mppt_current_per_string_,
        this->rated_battery_voltage_,   this->rated_mppt_tracker_count_};
    sensor::Sensor *const defaults[] = {
        this->default_feed_ac_high_voltage_,
        this->default_feed_ac_low_voltage_,
        this->default_feed_ac_high_frequency_,
        this->default_feed_ac_low_frequency_,
        this->default_mppt_high_voltage_,
        this->default_mppt_low_voltage_,
        this->default_solar_high_voltage_,
        this->default_solar_low_voltage_,
        this->default_solar_high_average_voltage_,
        this->default_lcd_sleep_seconds_,
        this->default_battery_maximum_charge_current_,
        this->default_battery_constant_charge_voltage_,
        this->default_battery_float_charge_voltage_,
        this->default_feed_power_wait_seconds_,
        this->default_battery_under_voltage_,
        this->default_battery_under_back_voltage_,
        this->default_battery_weak_voltage_hybrid_,
        this->default_battery_weak_back_voltage_hybrid_,
        this->default_battery_stop_charge_current_,
        this->default_battery_recover_charge_voltage_};
    if (command == CommandId::CMD_PIRI) {
      for (auto *value : rated)
        if (value != nullptr)
          value->publish_state(NAN);
      invalidate_text_(this->rated_machine_type_);
      invalidate_text_(this->rated_topology_);
      invalidate_text_(this->rated_parallel_output_);
    } else {
      for (auto *value : defaults)
        if (value != nullptr)
          value->publish_state(NAN);
    }
  } else if (command == CommandId::CMD_FLAG) {
    invalidate_text_(this->last_flag_response_);
  } else if (command == CommandId::CMD_T) {
    invalidate_text_(this->inverter_datetime_);
  } else {
    sensor::Sensor *entity = nullptr;
    switch (command) {
    case CommandId::CMD_ET:
      entity = this->generated_energy_total_;
      break;
    case CommandId::CMD_ED:
      entity = this->generated_energy_today_;
      break;
    case CommandId::CMD_EM:
      entity = this->generated_energy_month_;
      break;
    case CommandId::CMD_EY:
      entity = this->generated_energy_year_;
      break;
    default:
      break;
    }
    if (entity != nullptr)
      entity->publish_state(NAN);
  }
}

void Mpi15k::invalidate_live_command_(CommandId command) {
  const auto invalidate_sensor = [](sensor::Sensor *entity) {
    if (entity != nullptr)
      entity->publish_state(NAN);
  };
  const auto invalidate_binary = [](binary_sensor::BinarySensor *entity) {
    if (entity != nullptr)
      entity->invalidate_state();
  };
  if (command == CommandId::CMD_GS) {
    sensor::Sensor *const sensors[] = {this->pv_voltage_1_,
                                       this->pv_voltage_2_,
                                       this->pv_current_1_,
                                       this->pv_current_2_,
                                       this->battery_voltage_,
                                       this->battery_capacity_,
                                       this->battery_current_,
                                       this->ac_input_voltage_r_,
                                       this->ac_input_voltage_s_,
                                       this->ac_input_voltage_t_,
                                       this->ac_input_frequency_,
                                       this->ac_input_current_r_,
                                       this->ac_input_current_s_,
                                       this->ac_input_current_t_,
                                       this->ac_output_voltage_r_,
                                       this->ac_output_voltage_s_,
                                       this->ac_output_voltage_t_,
                                       this->ac_output_frequency_,
                                       this->ac_output_current_r_,
                                       this->ac_output_current_s_,
                                       this->ac_output_current_t_,
                                       this->internal_temperature_,
                                       this->component_max_temperature_,
                                       this->external_battery_temperature_};
    for (auto *entity : sensors)
      invalidate_sensor(entity);
    invalidate_binary(this->setting_changed_);
  } else if (command == CommandId::CMD_PS) {
    sensor::Sensor *const sensors[] = {this->solar_input_power_1_,
                                       this->solar_input_power_2_,
                                       this->battery_power_,
                                       this->ac_input_active_power_r_,
                                       this->ac_input_active_power_s_,
                                       this->ac_input_active_power_t_,
                                       this->ac_input_total_active_power_,
                                       this->ac_output_active_power_r_,
                                       this->ac_output_active_power_s_,
                                       this->ac_output_active_power_t_,
                                       this->ac_output_total_active_power_,
                                       this->ac_output_apparent_power_r_,
                                       this->ac_output_apparent_power_s_,
                                       this->ac_output_apparent_power_t_,
                                       this->ac_output_total_apparent_power_,
                                       this->ac_output_power_percentage_};
    for (auto *entity : sensors)
      invalidate_sensor(entity);
    invalidate_binary(this->ac_output_connected_);
    invalidate_binary(this->solar_input_1_working_);
    invalidate_binary(this->solar_input_2_working_);
    invalidate_text_(this->battery_power_direction_);
    invalidate_text_(this->dc_ac_power_direction_);
    invalidate_text_(this->line_power_direction_);
  } else if (command == CommandId::CMD_MOD) {
    invalidate_text_(this->operating_mode_);
  } else if (command == CommandId::CMD_WS) {
    binary_sensor::BinarySensor *const warnings[] = {
        this->warning_solar_input_1_loss_,
        this->warning_solar_input_2_loss_,
        this->warning_solar_input_1_voltage_high_,
        this->warning_solar_input_2_voltage_high_,
        this->warning_battery_under_voltage_,
        this->warning_battery_low_voltage_,
        this->warning_battery_disconnected_,
        this->warning_battery_over_voltage_,
        this->warning_battery_low_hybrid_,
        this->warning_grid_voltage_high_loss_,
        this->warning_grid_voltage_low_loss_,
        this->warning_grid_frequency_high_loss_,
        this->warning_grid_frequency_low_loss_,
        this->warning_ac_input_average_voltage_over_,
        this->warning_ac_input_voltage_loss_,
        this->warning_ac_input_frequency_loss_,
        this->warning_ac_input_island_,
        this->warning_ac_input_phase_dislocation_,
        this->warning_over_temperature_,
        this->warning_overload_,
        this->warning_emergency_power_off_,
        this->warning_ac_input_wave_loss_};
    for (auto *entity : warnings)
      invalidate_binary(entity);
  }
}

void Mpi15k::invalidate_text_(text_sensor::TextSensor *entity) {
  if (entity == nullptr || !entity->has_state())
    return;
  entity->set_has_state(false);
#if defined(USE_CONTROLLER_REGISTRY) && defined(USE_TEXT_SENSOR)
  ControllerRegistry::notify_text_sensor_update(entity);
#endif
}

void Mpi15k::update_communication_() {
  if (this->communication_ != nullptr && this->communication_state_ &&
      millis() - this->last_valid_response_ > COMMUNICATION_TIMEOUT) {
    this->communication_state_ = false;
    this->communication_->publish_state(false);
    ESP_LOGW(TAG, "Communication unavailable: no valid PI17 response for 60 s");
  }
}

} // namespace esphome::mpi15k
