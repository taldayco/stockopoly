#pragma once
#include "libraries.hpp"
#include <string> 
#include <random>
class Money {
public:
    // Formats an integer amount into a dollar string (e.g., 1500 -> "$1,500", -200 -> "-$200")
    static std::string formatMoney(int amount);

    // Generates a random integer between min and inclusive max for market swings or rolls
    static int getRandom(int min, int max);
    static string generateRoomCode(int length = 5);
};