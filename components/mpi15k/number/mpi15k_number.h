#pragma once

#include "../mpi15k.h"
#include "esphome/components/number/number.h"

namespace esphome::mpi15k {

class MaximumChargeCurrentNumber : public number::Number,
                                   public Parented<Mpi15k> {
protected:
  void control(float value) override;
};

class MaximumAcChargeCurrentNumber : public number::Number,
                                     public Parented<Mpi15k> {
protected:
  void control(float value) override;
};

class MaximumDischargeCurrentNumber : public number::Number,
                                      public Parented<Mpi15k> {
protected:
  void control(float value) override;
};

} // namespace esphome::mpi15k
