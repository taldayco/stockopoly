#pragma once
#include "Rng.h"

// stand in for Part B's generator. three lines, and the same seed always
// gives the same sequence
class StubRng : public Rng {
public:
  explicit StubRng(unsigned newSeed);
  unsigned next() override;

private:
  unsigned state; // the generator is just a number
};
