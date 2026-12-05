#include "Deck.hpp"

#include <chrono> 


void Deck::shufflePile(vector<Card*>& pile) {
    unsigned seed = static_cast<unsigned>(std::chrono::system_clock::now().time_since_epoch().count());
    static std::mt19937 gen(seed);
    std::shuffle(pile.begin(), pile.end(), gen);
}
// --- Derived Card Implementations ---
void CashCard::applyEffect(int& playerCash, Portfolio& market) {
    playerCash += cashDelta;
}

void StockDeltaCard::applyEffect(int& playerCash, Portfolio& market) {
    market.applyStockDelta(ticker, delta);
}

// --- Deck Manager Implementation ---
Deck::Deck() {
    initDecks();
    shufflePile(chanceDrawPile);
    shufflePile(communityDrawPile);
}

Deck::~Deck() {
    // Clean up dynamically allocated Card pointers
    for (Card* c : chanceDrawPile) delete c;
    for (Card* c : chanceDiscardPile) delete c;
    for (Card* c : communityDrawPile) delete c;
    for (Card* c : communityDiscardPile) delete c;
}



void Deck::initDecks() {
    // 16 Chance Cards (Mix of Cash and Stock Market events)
    chanceDrawPile.push_back(new StockDeltaCard("Apex Tech unveils breakthrough AI chip! TECH rises $25.", "TECH", 25));
    chanceDrawPile.push_back(new StockDeltaCard("Server outage hits Apex Tech! TECH drops $20.", "TECH", -20));
    chanceDrawPile.push_back(new StockDeltaCard("Global Energy discovers new offshore reserve! OIL rises $20.", "OIL", 20));
    chanceDrawPile.push_back(new StockDeltaCard("Pipeline regulation stalls Global Energy. OIL drops $15.", "OIL", -15));
    chanceDrawPile.push_back(new StockDeltaCard("Helix Bio passes Phase 3 clinical trials! BIO rises $30.", "BIO", 30));
    chanceDrawPile.push_back(new StockDeltaCard("FDA delays Helix Bio approval. BIO drops $25.", "BIO", -25));
    chanceDrawPile.push_back(new StockDeltaCard("Holiday surge boosts Omni Retail! RETAIL rises $15.", "RETAIL", 15));
    chanceDrawPile.push_back(new StockDeltaCard("Supply chain crunch hits Omni Retail. RETAIL drops $10.", "RETAIL", -10));
    chanceDrawPile.push_back(new CashCard("Quarterly stock dividends pay out! Collect $150.", 150));
    chanceDrawPile.push_back(new CashCard("SEC trading fine! Pay $100.", -100));
    chanceDrawPile.push_back(new CashCard("Bank error in your favor! Collect $200.", 200));
    chanceDrawPile.push_back(new CashCard("Capital gains tax due. Pay $150.", -150));
    chanceDrawPile.push_back(new CashCard("Brokerage sign-up bonus! Collect $50.", 50));
    chanceDrawPile.push_back(new CashCard("Margin call penalty! Pay $75.", -75));
    chanceDrawPile.push_back(new CashCard("Early investor payout! Collect $100.", 100));
    chanceDrawPile.push_back(new CashCard("Day-trading losses. Pay $50.", -50));

    // 16 Community Chest Cards
    communityDrawPile.push_back(new CashCard("Tax refund arrives! Collect $100.", 100));
    communityDrawPile.push_back(new CashCard("Doctor's fees. Pay $50.", -50));
    communityDrawPile.push_back(new CashCard("From sale of stock you get $50.", 50));
    communityDrawPile.push_back(new CashCard("Holiday fund matures! Receive $100.", 100));
    communityDrawPile.push_back(new CashCard("Income tax refund! Collect $20.", 20));
    communityDrawPile.push_back(new CashCard("Life insurance matures! Collect $100.", 100));
    communityDrawPile.push_back(new CashCard("Pay hospital fees of $100.", -100));
    communityDrawPile.push_back(new CashCard("Pay school fees of $50.", -50));
    communityDrawPile.push_back(new CashCard("Receive $25 consultancy fee.", 25));
    communityDrawPile.push_back(new CashCard("You inherit $100!", 100));
    communityDrawPile.push_back(new StockDeltaCard("Tech sector rally! TECH rises $15.", "TECH", 15));
    communityDrawPile.push_back(new StockDeltaCard("Energy market dip. OIL drops $10.", "OIL", -10));
    communityDrawPile.push_back(new StockDeltaCard("Biotech grant announced! BIO rises $20.", "BIO", 20));
    communityDrawPile.push_back(new StockDeltaCard("Consumer spending slows. RETAIL drops $10.", "RETAIL", -10));
    communityDrawPile.push_back(new CashCard("You won second prize in a beauty contest! Collect $10.", 10));
    communityDrawPile.push_back(new CashCard("Annual portfolio audit fee. Pay $50.", -50));
}

Card* Deck::drawChance() {
    if (chanceDrawPile.empty()) {
        chanceDrawPile = chanceDiscardPile;
        chanceDiscardPile.clear();
        shufflePile(chanceDrawPile);
    }
    Card* drawn = chanceDrawPile.back();
    chanceDrawPile.pop_back();
    chanceDiscardPile.push_back(drawn);
    return drawn;
}

Card* Deck::drawCommunity() {
    if (communityDrawPile.empty()) {
        communityDrawPile = communityDiscardPile;
        communityDiscardPile.clear();
        shufflePile(communityDrawPile);
    }
    Card* drawn = communityDrawPile.back();
    communityDrawPile.pop_back();
    communityDiscardPile.push_back(drawn);
    return drawn;
}