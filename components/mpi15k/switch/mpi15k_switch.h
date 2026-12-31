#pragma once

#include "../mpi15k.h"
#include "esphome/components/switch/switch.h"

namespace esphome::mpi15k {

class AcChargeBatteryEnabledSwitch : public switch_::Switch,
                                     public Parented<Mpi15k> {
protected:
  void write_state(bool state) override;
};

} // namespace esphome::mpi15k
