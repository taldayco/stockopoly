#include "TestStubRng.h"

#include "StubRng.h"
#include "TestReport.h"

bool TestStubRng::runAllTests() {
  // && after the call so a failure never skips the rest
  bool allPassed = true;
  allPassed = testSameSeedSameSequence() && allPassed;
  allPassed = testDifferentSeedsDiffer() && allPassed;
  allPassed = testBelowStaysInRange() && allPassed;
  allPassed = testZeroSeedStillRuns() && allPassed;
  return allPassed;
}

// Two generators from the same seed must agree on every value or a game
// could never be replayed.
bool TestStubRng::testSameSeedSameSequence() {
  StubRng first(42);
  StubRng second(42);

  bool passed = true;
  for (int i = 0; i < 100; i++) {
    passed = passed && first.next() == second.next();
  }
  return report("testSameSeedSameSequence", passed);
}

// Different seeds must not line up or every room gets the same code.
bool TestStubRng::testDifferentSeedsDiffer() {
  StubRng first(1);
  StubRng second(2);

  int matches = 0;
  for (int i = 0; i < 100; i++) {
    if (first.next() == second.next()) {
      matches++;
    }
  }
  return report("testDifferentSeedsDiffer", matches == 0);
}

// below(n) picks room code letters so it can never return n or a negative.
bool TestStubRng::testBelowStaysInRange() {
  StubRng rng(7);

  bool passed = true;
  for (int i = 0; i < 1000; i++) {
    int value = rng.below(32);
    passed = passed && value >= 0 && value < 32;
  }
  // n of zero or less has no range so it gives zero
  passed = passed && rng.below(0) == 0 && rng.below(-5) == 0;
  return report("testBelowStaysInRange", passed);
}

// xorshift of zero stays zero so the constructor guards it. A zero seed
// still has to change between calls.
bool TestStubRng::testZeroSeedStillRuns() {
  StubRng rng(0);
  unsigned first = rng.next();
  unsigned second = rng.next();
  return report("testZeroSeedStillRuns", first != 0 && first != second);
}
