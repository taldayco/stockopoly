#include "Money.hpp"
#include <string> 
#include <random>

#include <chrono> 

int Money::getRandom(int min, int max) {
    // Seed with current high-resolution time so every run is unique
    unsigned seed = static_cast<unsigned>(std::chrono::system_clock::now().time_since_epoch().count());
    static std::mt19937 gen(seed);
    std::uniform_int_distribution<int> dis(min, max);
    return dis(gen);
}


string Money::formatMoney(int amount) {
    bool isNegative = amount < 0;
    int absAmount = isNegative ? -amount : amount;

    string numStr = std::to_string(absAmount);
    int n = numStr.length();
    std::string formatted = "";

    // Insert commas every 3 digits from the right
    int count = 0;
    for (int i = n - 1; i >= 0; --i) {
        formatted = numStr[i] + formatted;
        count++;
        if (count % 3 == 0 && i != 0) {
            formatted = "," + formatted;
        }
    }

    return isNegative ? "-$" + formatted : "$" + formatted;
}
string Money::generateRoomCode(int length) {
    const string chars = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    string code = "";
    for (int i = 0; i < length; ++i) {
        code += chars[getRandom(0, static_cast<int>(chars.length()) - 1)];
    }
    return code;
}
