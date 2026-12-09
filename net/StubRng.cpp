#include "StubRng.h"

// xorshift sticks at zero forever so a zero seed gets a fixed value instead
StubRng::StubRng(unsigned newSeed)
    : state(newSeed == 0 ? 2463534242u : newSeed) {}

int StubRng::below(int n) {
  if (n <= 0) {
    return 0;
  }
  return static_cast<int>(next() % static_cast<unsigned>(n));
}

unsigned StubRng::next() {
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return state;
}
