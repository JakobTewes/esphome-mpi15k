#pragma once

#include "../mpi15k.h"
#include "esphome/components/button/button.h"
#include "esphome/core/helpers.h"

namespace esphome::mpi15k {

class SyncTimeButton final : public button::Button, public Parented<Mpi15k> {
public:
  void press_action() override;
};

} // namespace esphome::mpi15k
