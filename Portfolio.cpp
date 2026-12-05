#include "Portfolio.hpp"
#include "Money.hpp"

// Define static shared market map
std::map<string, Stock> Portfolio::marketStocks;

Portfolio::Portfolio() {
    if (marketStocks.empty()) {
        initMarket();
    }
}

void Portfolio::initMarket() {
    marketStocks["TECH"] = { "Apex Tech", "TECH", 100 };
    marketStocks["OIL"] = { "Global Energy", "OIL", 75 };
    marketStocks["BIO"] = { "Helix Bio", "BIO", 120 };
    marketStocks["RETAIL"] = { "Omni Retail", "RETAIL", 50 };
}

void Portfolio::applyStockDelta(string ticker, int delta) {
    if (marketStocks.find(ticker) != marketStocks.end()) {
        marketStocks[ticker].currentPrice += delta;
        if (marketStocks[ticker].currentPrice < 5) {
            marketStocks[ticker].currentPrice = 5;
        }
    }
}

void Portfolio::tickMarket() {
    for (auto& pair : marketStocks) {
        int fluctuation = Money::getRandom(-5, 5);
        pair.second.currentPrice += fluctuation;
        if (pair.second.currentPrice < 5) {
            pair.second.currentPrice = 5;
        }
    }
}

bool Portfolio::buyShares(string ticker, int quantity, int& playerCash) {
    if (marketStocks.find(ticker) == marketStocks.end() || quantity <= 0) return false;
    int totalCost = marketStocks[ticker].currentPrice * quantity;
    if (playerCash < totalCost) return false;

    playerCash -= totalCost;
    playerHoldings[ticker] += quantity;
    return true;
}

bool Portfolio::sellShares(string ticker, int quantity, int& playerCash) {
    if (playerHoldings.find(ticker) == playerHoldings.end() || quantity <= 0) return false;
    if (playerHoldings[ticker] < quantity) return false;

    playerHoldings[ticker] -= quantity;
    playerCash += marketStocks[ticker].currentPrice * quantity;
    return true;
}

int Portfolio::liquidateAllShares(int& playerCash) {
    int cashRaised = 0;
    for (auto& pair : playerHoldings) {
        string ticker = pair.first;
        int shares = pair.second;
        if (shares > 0 && marketStocks.find(ticker) != marketStocks.end()) {
            cashRaised += shares * marketStocks[ticker].currentPrice;
            pair.second = 0;
        }
    }
    playerCash += cashRaised;
    return cashRaised;
}

int Portfolio::calculateNetWorth(int playerCash) const {
    int totalStockValue = 0;
    for (const auto& pair : playerHoldings) {
        string ticker = pair.first;
        int shares = pair.second;
        if (marketStocks.find(ticker) != marketStocks.end()) {
            totalStockValue += shares * marketStocks.at(ticker).currentPrice;
        }
    }
    return playerCash + totalStockValue;
}

const std::map<string, Stock>& Portfolio::getAvailableStocks() {
    return marketStocks;
}

int Portfolio::getShareCount(string ticker) const {
    auto it = playerHoldings.find(ticker);
    if (it != playerHoldings.end()) {
        return it->second;
    }
    return 0;
}