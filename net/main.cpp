#include <iostream>

#include "TestClient.h"
#include "TestServer.h"

int main() {
  bool allPassed = true;

  TestServer serverTests;
  allPassed = serverTests.runAllTests() && allPassed;

  TestClient clientTests;
  allPassed = clientTests.runAllTests() && allPassed;

  std::cout << std::endl
            << (allPassed ? "All tests passed" : "Some tests FAILED")
            << std::endl;
  return allPassed ? 0 : 1;
}
