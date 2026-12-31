#pragma once

#include "../mpi15k.h"
#include "esphome/components/select/select.h"

namespace esphome::mpi15k {

class SolarEnergyDistributionPrioritySelect : public select::Select,
                                              public Parented<Mpi15k> {
protected:
  void control(const std::string &value) override;
};

} // namespace esphome::mpi15k
