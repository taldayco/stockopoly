#include "TestRoomCode.h"

#include <set>
#include <string>

#include "RoomCode.h"
#include "StubRng.h"
#include "TestReport.h"

bool TestRoomCode::runAllTests() {
  bool allPassed = true;
  allPassed = testCodeHasFiveCharacters() && allPassed;
  allPassed = testCodeUsesOnlySafeCharacters() && allPassed;
  allPassed = testCodesAreUnique() && allPassed;
  allPassed = testValidationRejectsBadCodes() && allPassed;
  allPassed = testNormalizeUppercasesAndTrims() && allPassed;
  allPassed = testTokenIsHex() && allPassed;
  return allPassed;
}

bool TestRoomCode::testCodeHasFiveCharacters() {
  StubRng rng(1);
  std::string code = makeRoomCode(rng);
  return report("testCodeHasFiveCharacters",
                static_cast<int>(code.size()) == ROOM_CODE_LENGTH);
}

// Many codes, and the look alike characters never show up, or anything
// outside capitals and digits.
bool TestRoomCode::testCodeUsesOnlySafeCharacters() {
  StubRng rng(2);
  const std::string banned = "0O1Il";

  bool passed = true;
  for (int i = 0; i < 1000; i++) {
    std::string code = makeRoomCode(rng);
    for (char c : code) {
      bool capital = c >= 'A' && c <= 'Z';
      bool digit = c >= '2' && c <= '9';
      passed =
          passed && (capital || digit) && banned.find(c) == std::string::npos;
    }
    // every code also passes its own validator
    passed = passed && isValidRoomCode(code);
  }
  return report("testCodeUsesOnlySafeCharacters", passed);
}

// The server should check new codes against existing rooms.
bool TestRoomCode::testCodesAreUnique() {
  StubRng rng(3);
  std::set<std::string> seen;
  for (int i = 0; i < 1000; i++) {
    seen.insert(makeRoomCode(rng));
  }
  return report("testCodesAreUnique", seen.size() == 1000);
}

// Anything mistyped comes back false instead of matching a room by accident.
bool TestRoomCode::testValidationRejectsBadCodes() {
  bool passed = isValidRoomCode("ABCDE") && isValidRoomCode("23456") &&
                isValidRoomCode("H7K2P");
  passed = passed && !isValidRoomCode("") && !isValidRoomCode("ABCD") &&
           !isValidRoomCode("ABCDEF");
  passed = passed && !isValidRoomCode("ABC01") && !isValidRoomCode("ABCDO") &&
           !isValidRoomCode("ABCDI");
  passed = passed && !isValidRoomCode("abcde") && !isValidRoomCode("AB CD") &&
           !isValidRoomCode("ABC-D");
  return report("testValidationRejectsBadCodes", passed);
}

// People type lowercase with spaces, so " ab cde " becomes ABCDE and a clean
// code is left alone.
bool TestRoomCode::testNormalizeUppercasesAndTrims() {
  bool passed = normalizeRoomCode(" ab cde ") == "ABCDE" &&
                normalizeRoomCode("ABCDE") == "ABCDE" &&
                normalizeRoomCode("h7k2p\n") == "H7K2P" &&
                normalizeRoomCode("") == "";
  return report("testNormalizeUppercasesAndTrims", passed);
}

// 32 hex characters, and two in a row differ so one seat can never rejoin as
// another.
bool TestRoomCode::testTokenIsHex() {
  StubRng rng(4);
  std::string first = makeToken(rng);
  std::string second = makeToken(rng);

  bool passed =
      static_cast<int>(first.size()) == TOKEN_LENGTH && first != second;
  for (char c : first) {
    bool digit = c >= '0' && c <= '9';
    bool lowerHex = c >= 'a' && c <= 'f';
    passed = passed && (digit || lowerHex);
  }
  return report("testTokenIsHex", passed);
}
