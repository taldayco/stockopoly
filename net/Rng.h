#pragma once

// all the network code needs from Part B's generator.
class Rng {
public:
  virtual ~Rng() = default;
  // one uniform 32 bit value
  virtual unsigned next() = 0;
  // next() squeezed into 0 to n - 1 so callers skip the modulo
  int below(int n) {
    return n <= 0 ? 0 : static_cast<int>(next() % static_cast<unsigned>(n));
  }
};
