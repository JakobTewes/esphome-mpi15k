#include "mpi15k_button.h"

#include "esphome/core/log.h"

namespace esphome::mpi15k {

static const char *const TAG = "mpi15k.button";

void SyncTimeButton::press_action() {
  if (!this->parent_->queue_time_sync())
    ESP_LOGW(TAG,
             "DAT time synchronization not queued (invalid clock or busy)");
}

} // namespace esphome::mpi15k
