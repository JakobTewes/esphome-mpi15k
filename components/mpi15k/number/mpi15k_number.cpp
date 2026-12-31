#include "mpi15k_number.h"

namespace esphome::mpi15k {

void MaximumChargeCurrentNumber::control(float value) {
  this->parent_->queue_maximum_charge_current(value);
}

void MaximumAcChargeCurrentNumber::control(float value) {
  this->parent_->queue_maximum_ac_charge_current(value);
}

void MaximumDischargeCurrentNumber::control(float value) {
  this->parent_->queue_maximum_discharge_current(value);
}

} // namespace esphome::mpi15k
