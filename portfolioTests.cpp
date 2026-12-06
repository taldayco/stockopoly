#include "libraries.hpp"
#include "Money.hpp"
#include "Portfolio.hpp"
#include "Deck.hpp"

//int main() {
//    int playerCash = 1500;
//    Portfolio myPortfolio;
//    Deck gameDeck;
//
//    int choice = 0;
//    while (choice != 5) { // Changed from 4 to 5 so 5 is now Exit
//        cout << "\n===============================" << endl;
//        cout << "       STOCKOPOLY TEST MENU    " << endl;
//        cout << "===============================" << endl;
//        cout << "Current Cash: " << Money::formatMoney(playerCash) << endl;
//        cout << "Total Net Worth: " << Money::formatMoney(myPortfolio.calculateNetWorth(playerCash)) << endl;
//        cout << "-------------------------------" << endl;
//        cout << "1. View Stock Market & Buy Shares" << endl;
//        cout << "2. Draw Chance Card" << endl;
//        cout << "3. Draw Community Chest Card" << endl;
//        cout << "4. Roll Dice (Test Movement)" << endl;
//        cout << "5. Exit Test" << endl;
//        cout << "Enter your choice: ";
//        cin >> choice;
//
//        if (choice == 1) {
//            cout << "\n--- AVAILABLE STOCKS ---" << endl;
//            for (const auto& pair : myPortfolio.getAvailableStocks()) {
//                cout << "Ticker: [" << pair.first << "] " << pair.second.name
//                    << " | Price: " << Money::formatMoney(pair.second.currentPrice)
//                    << " | Owned: " << myPortfolio.getShareCount(pair.first) << endl;
//            }
//            string targetTicker;
//            int qty;
//            cout << "Enter ticker to buy (e.g., TECH): ";
//            cin >> targetTicker;
//            cout << "Enter quantity to buy: ";
//            cin >> qty;
//
//            auto stocks = myPortfolio.getAvailableStocks();
//            if (stocks.find(targetTicker) != stocks.end()) {
//                int cost = stocks[targetTicker].currentPrice * qty;
//                if (playerCash >= cost) {
//                    playerCash -= cost;
//                    myPortfolio.buyShares(targetTicker, qty, stocks[targetTicker].currentPrice);
//                    cout << "Successfully bought " << qty << " shares of " << targetTicker << "!" << endl;
//                }
//                else {
//                    cout << "Not enough cash!" << endl;
//                }
//            }
//            else {
//                cout << "Invalid ticker!" << endl;
//            }
//        }
//        else if (choice == 2) {
//            Card* chance = gameDeck.drawChance();
//            cout << "\n[CHANCE CARD]: " << chance->getDescription() << endl;
//            chance->applyEffect(playerCash, myPortfolio);
//        }
//        else if (choice == 3) {
//            Card* community = gameDeck.drawCommunity();
//            cout << "\n[COMMUNITY CHEST]: " << community->getDescription() << endl;
//            community->applyEffect(playerCash, myPortfolio);
//        }
//        else if (choice == 4) {
//            // --- DICE ROLL TEST GOES HERE ---
//            int die1 = Money::getRandom(1, 6);
//            int die2 = Money::getRandom(1, 6);
//            int totalRoll = die1 + die2;
//
//            cout << "\nYou rolled a " << die1 << " and a " << die2
//                << " (Total Movement: " << totalRoll << " spaces)!" << endl;
//
//            if (die1 == die2) {
//                cout << "Doubles! You get another turn!" << endl;
//            }
//        }
//    }
//
//    cout << "\nGame loop exited. Final Net Worth: " << Money::formatMoney(myPortfolio.calculateNetWorth(playerCash)) << endl;
//    return 0;
//}