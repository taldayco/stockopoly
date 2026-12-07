#include "MoneyRng.h"

#include "../Money.hpp"

int MoneyRng::below(int n) {
  if (n <= 0) {
    return 0;
  }
  return Money::getRandom(0, n - 1);
}
