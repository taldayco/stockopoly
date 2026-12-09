#pragma once
#include "Rng.h"

#include <string>

const int ROOM_CODE_LENGTH = 5;
// a rejoin token should be a secret only the seat's client knows
const int TOKEN_LENGTH = 32;

std::string makeRoomCode(Rng &rng);
bool isValidRoomCode(const std::string &code);
std::string normalizeRoomCode(const std::string &typed);
std::string makeToken(Rng &rng);
