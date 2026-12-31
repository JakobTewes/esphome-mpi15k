#include "mpi15k_switch.h"

namespace esphome::mpi15k {

void AcChargeBatteryEnabledSwitch::write_state(bool state) {
  this->parent_->queue_ac_charge_battery_enabled(state);
}

} // namespace esphome::mpi15k
