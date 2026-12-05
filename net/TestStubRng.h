#pragma once

class TestStubRng {
public:
  // false if any test failed
  bool runAllTests();

  bool testSameSeedSameSequence();
  bool testDifferentSeedsDiffer();
  bool testBelowStaysInRange();
  bool testZeroSeedStillRuns();
};
