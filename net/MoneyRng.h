#pragma once
#include "Rng.h"

class MoneyRng : public Rng {
public:
  int below(int n) override;
};
