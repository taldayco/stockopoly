#include "StubRng.h"

// xorshift sticks at zero forever so a zero seed gets a fixed value instead
StubRng::StubRng(unsigned newSeed)
    : state(newSeed == 0 ? 2463534242u : newSeed) {}

unsigned StubRng::next() {
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return state;
}
