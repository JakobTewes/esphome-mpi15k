#include "mpi15k_select.h"

namespace esphome::mpi15k {

void SolarEnergyDistributionPrioritySelect::control(const std::string &value) {
  this->parent_->queue_solar_energy_distribution_priority(value);
}

} // namespace esphome::mpi15k
