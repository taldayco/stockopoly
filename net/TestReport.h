#pragma once
#include <iostream>
#include <string>

// helper function used by tests to report their result
inline bool report(const std::string &testName, bool passed) {
  std::cout << testName << ": " << (passed ? "PASSED" : "FAILED") << std::endl;
  return passed;
}
