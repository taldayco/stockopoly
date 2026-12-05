#pragma once
//  Sorry, I left 
//struct randomEffect {//Stores effect of each card
//	int type; //0 for losing money, 1 for gaining money, 2 for moving to a specific space, 3 for nearest utility, 4 for nearest railroad, 5 for get out of jail free, 6 for moving back spaces, 7 for going to jail, 8 for collecting money from all players, 9 to pay all players, 10 for general repairs, and 11 for street repairs
//	int typeNum; //Number that applies to the type. For example, if type is 0, this is amount of money lost, and opposite with 1. Or if type is 2, this is the space moved to. The others don't need a number as there's only one card for each, so the behavior is known and can be hard-coded.
//};
//
//class chanceDeck { //Deck of chance cards. Must be copied for the community chest deck, same behavior but different cards.
//public:
//	chanceDeck();
//	void shuffle();
//	randomEffect& drawCard() { //Draws a card, and pops an element from drawOrder. If empty, generates a new random order of the deck.
//		if (drawOrder.empty()) {
//			this->shuffle();
//		}
//		randomEffect& card = chanceCards[drawOrder.back()];
//		drawOrder.pop_back();
//		return card;
//	}
//private:
//	vector<randomEffect> chanceCards;
//	vector<int> drawOrder; //Randomly generated vector of ints-each int represents a card in the deck.
//};