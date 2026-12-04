#pragma once

#include "libraries.hpp"
#include <map>

struct Stock {
    string name;
    string ticker;
    int currentPrice;
};

class Portfolio {
public:
    Portfolio();

    // Resets the shared market at the start of a match
    static void initMarket();

    // Adjusts a specific stock's price across the entire game
    static void applyStockDelta(string ticker, int delta);

    // Optional: Small random price fluctuation for Section 3's "Market Open" event
    static void tickMarket();

    // Buy, sell, or force-liquidate shares for this specific player
    bool buyShares(string ticker, int quantity, int& playerCash);
    bool sellShares(string ticker, int quantity, int& playerCash);
    int liquidateAllShares(int& playerCash);

    // Calculates total player net worth: cash + total value of owned stocks
    int calculateNetWorth(int playerCash) const;

    // Getters for display & JSON snapshots
    static const std::map<string, Stock>& getAvailableStocks();
    int getShareCount(string ticker) const;

private:
    static std::map<string, Stock> marketStocks; // Shared across all players
    std::map<string, int> playerHoldings;          // Unique to each player
};