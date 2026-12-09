#pragma once
#include <iostream>
#include <string>

inline bool report(const std::string &testName, bool passed) {
  std::cout << testName << ": " << (passed ? "PASSED" : "FAILED") << std::endl;
  return passed;
}
