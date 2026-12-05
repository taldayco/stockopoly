#pragma once

#include "libraries.hpp"
#include "Portfolio.hpp"
#include <algorithm>
#include <random>
#include <string>
// Abstract Base Class for Polymorphism
class Card {
public:
    Card(std::string desc) : description(desc) {}
    virtual ~Card() {}

    string getDescription() const { return description; }

    // Pure virtual function overridden by derived card types
    virtual void applyEffect(int& playerCash, Portfolio& market) = 0;

protected:
    std::string description;
};

// Derived Card 1: Modifies player's cash balance
class CashCard : public Card {
public:
    CashCard(std::string desc, int amount) : Card(desc), cashDelta(amount) {}
    void applyEffect(int& playerCash, Portfolio& market) override;

private:
    int cashDelta;
};

// Derived Card 2: Modifies a stock's price in the market
class StockDeltaCard : public Card {
public:
    StockDeltaCard(std::string desc, std::string stockTicker, int priceDelta)
        : Card(desc), ticker(stockTicker), delta(priceDelta) {
    }
    void applyEffect(int& playerCash, Portfolio& market) override;

private:
    std::string ticker;
    int delta;
};

// Deck Manager handling Chance & Community Chest + Auto-Reshuffle
class Deck {
public:
    Deck();
    ~Deck();

    // Draws top card, moves it to discard pile, and reshuffles if empty
    Card* drawChance();
    Card* drawCommunity();

private:
    vector<Card*> chanceDrawPile;
    vector<Card*> chanceDiscardPile;

    vector<Card*> communityDrawPile;
    vector<Card*> communityDiscardPile;

    void initDecks();
    void shufflePile(vector<Card*>& pile);
};