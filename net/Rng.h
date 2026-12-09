#pragma once

// all the network code needs from Part B's generator.
class Rng {
public:
  virtual ~Rng() = default;
  // 0 to n - 1, the one call room codes, tokens and seeds need
  virtual int below(int n) = 0;
};
