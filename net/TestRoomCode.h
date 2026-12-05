#pragma once

class TestRoomCode {
public:
  // false if any test failed
  bool runAllTests();

  bool testCodeHasFiveCharacters();
  bool testCodeUsesOnlySafeCharacters();
  bool testCodesAreUnique();
  bool testValidationRejectsBadCodes();
  bool testNormalizeUppercasesAndTrims();
  bool testTokenIsHex();
};
