#include "RoomCode.h"

#include <cctype>

const std::string ROOM_CODE_ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
const std::string HEX_DIGITS = "0123456789abcdef";

std::string makeRoomCode(Rng &rng) {
  std::string code;
  for (int i = 0; i < ROOM_CODE_LENGTH; i++) {
    code += ROOM_CODE_ALPHABET[rng.below(
        static_cast<int>(ROOM_CODE_ALPHABET.size()))];
  }
  return code;
}

bool isValidRoomCode(const std::string &code) {
  if (static_cast<int>(code.size()) != ROOM_CODE_LENGTH) {
    return false;
  }
  for (char c : code) {
    // npos means the character is not in the alphabet
    if (ROOM_CODE_ALPHABET.find(c) == std::string::npos) {
      return false;
    }
  }
  return true;
}

std::string normalizeRoomCode(const std::string &typed) {
  std::string code;
  for (char c : typed) {
    // toupper and isspace want an unsigned char or non ascii misbehaves
    unsigned char uc = static_cast<unsigned char>(c);
    if (!std::isspace(uc)) {
      code += static_cast<char>(std::toupper(uc));
    }
  }
  return code;
}

std::string makeToken(Rng &rng) {
  std::string token;
  for (int i = 0; i < TOKEN_LENGTH; i++) {
    token += HEX_DIGITS[rng.below(static_cast<int>(HEX_DIGITS.size()))];
  }
  return token;
}
