#include "group.h"

void Group::takeTurn(int rollOne, int rollTwo) {
	if (rollOne < 1 || rollTwo < 1 || rollOne > 6 || rollTwo > 6) {
		cout << "Error: Invalid dice input. Please fix this" << endl;
		return;
	}
	if (this->players.at(this->currentPlayer).inJail == -1) {
		this->normalTurn(rollOne, rollTwo);
		return;
	}
	else {
		this->jailTurn(rollOne, rollTwo);
		return;
	}
}

void Group::normalTurn(int rollOne, int rollTwo) {
	int prevSpace = this->players.at(this->currentPlayer).space;
	this->players.at(this->currentPlayer).space += rollOne + rollTwo;
	propertyData landedOn = this->spaces->getPropertyData((this->players.at(this->currentPlayer).space) % 40);
	
	int n1 = prevSpace / 40; //Int division of prev-check if player passed GO
	int n2 = (this->players.at(this->currentPlayer).space) / 40; //Int division of after
	//If n2 > n1, the player passed a multiple of 40, meaning they passed GO!
	if (n2 > n1) { //True if player passed GO or landed on it.
		this->players.at(this->currentPlayer).money += 200;
	}
	//Potential places for string return-could have an "event" that signals what happened, for GUI stuff
	if (landedOn.type == 1) { //Tax
		this->players.at(this->currentPlayer).money -= landedOn.cost;
	}
	else if (landedOn.type == 2) { //Chance
		Card* chanceCard = this->gameDeck->drawChance();
		chanceCard->applyEffect(this->players.at(this->currentPlayer).money, this->players.at(this->currentPlayer).playerPortfolio);
	}
	else if (landedOn.type == 3) { //Community Chest
		Card* communityChestCard = this->gameDeck->drawCommunity();
		communityChestCard->applyEffect(this->players.at(this->currentPlayer).money, this->players.at(this->currentPlayer).playerPortfolio);
	}
	else if (landedOn.type == 4 || landedOn.type == -1) {
		//Jail/Just visiting or free parking space-Nothing happens
	}
	else if (landedOn.type == 5 || landedOn.type == 6 || landedOn.type == 7) {
		if (landedOn.owner == -1) {
			/*bool isBought = buyProperty(landedOn);
			if (isBought == false) {
				auctionProperty(landedOn);
			}*/
			this->pendingPlayer = this->currentPlayer;
			this->pendingProperty = landedOn;
			this->purchasePending = true;
		}
		else if (landedOn.type == 6) {
			//Utility
			utilityRent(landedOn, rollOne, rollTwo);
		}
		else if (landedOn.type == 7) {
			//Railroad rent
			railRent(landedOn);
		}
		else {
			//Pay rent
			payRent(landedOn);
		}

	}
	else if (landedOn.type == 8) {
		//Go to jail space
		this->players.at(this->currentPlayer).getsExtraTurn = false;
		this->players.at(this->currentPlayer).space = 10; //Sprite movement logic could go here-or could just track before location and after and move sprite then
		this->players.at(this->currentPlayer).inJail = 3;
	}

	if (this->players.at(this->currentPlayer).money < 0) {
		//Bankruptcy
		//Button to declare bankruptcy or try to get out via trading/selling homes/mortgaging
	}
	if ((rollOne == rollTwo) && this->players.at(this->currentPlayer).getsExtraTurn == true) { //Added check for jail status to prevent moving after being sent to jail
		//Extra turn
		int die1 = Money::getRandom(1, 6);
		int die2 = Money::getRandom(1, 6);
		extraTurns++;
		this->takeExtra = true; //Extra turn is already automatically taken through GUI loop-can remove later maybe
		return;
	}
	else {
		this->players.at(this->currentPlayer).getsExtraTurn = true; //Reset if their turn proceeded normally
		this->currentPlayer++;
		if (this->currentPlayer >= this->players.size()) {
			this->currentPlayer = 0;
		}
		extraTurns = 0;
		return;
	}
}

void Group::jailTurn(int rollOne, int rollTwo) {
	bool payToGetOut = false; //CONFIRMATION FUNCTION FROM USER GOES HERE REMEMBER THIS NOTE!!!!!
	if (rollOne == rollTwo) {
		this->players.at(this->currentPlayer).inJail = -1;
		this->normalTurn(rollOne, rollTwo);
		return;
	}
	else if (payToGetOut) {
		this->players.at(this->currentPlayer).money -= 50;
		this->players.at(this->currentPlayer).inJail = -1;
		this->normalTurn(rollOne, rollTwo);
		return;
	}
	else {
		this->players.at(this->currentPlayer).inJail--;
		if (this->players.at(this->currentPlayer).inJail == 0) {
			this->players.at(this->currentPlayer).money -= 50;
			this->players.at(this->currentPlayer).inJail = -1;
			this->normalTurn(rollOne, rollTwo);
			return;
		}
		else {
			this->currentPlayer++;
			if (this->currentPlayer >= this->players.size()) {
				this->currentPlayer = 0;
			}
			return;
		}
	}
}

int Group::isGameOver() {
	int losers = 0; //Tracks num of bankrupt losers
	for (int i = 0; i < this->players.size(); i++) {
		if (this->players.at(i).money < 0) {
			losers++; //Find losers
		}
	}
	if (losers == this->players.size() - 1) {
		// One player remains
		for (int i = 0; i < this->players.size(); i++) {
			if (this->players.at(i).money >= 0) {
				return i; //Give winner
			}
		}
	}
	return -1; // No winner yet
}

void Group::auctionProperty(propertyData& property) { //Not finished
	
}

bool Group::buildHouse(int spotID) {
	propertyData& property = this->spaces->getPropertyData(spotID);
	int num;
	if (currentPlayer == 0) {
		num = this->players.size() - 1;
	}
	else {
		num = currentPlayer - 1; //Run house code with previous player:
	} //The house code runs AFTER a player's turn
	Player& player = this->players.at(num);
	if (property.type != 5) {
		//Not buildable
		return false;
	}
	if (property.owner != num) {
		//Not owned by player
		return false;
	}
	if (property.timesBuilt >= 5) {
		//Already fully built
		return false;
	}
	if (player.money < property.buildCost) {
		//Not enough money
		return false;
	}

	player.money -= property.buildCost;
	property.timesBuilt++;
	return true;
}

void Group::payRent(const propertyData& landedOn) {
	int rentOwed = 0;
	if (landedOn.timesBuilt == 0) {
		rentOwed = landedOn.baseRent;
		if (this->players.at(landedOn.owner).isMonopoly(landedOn.color) == true) {
			rentOwed *= 2;
		}
	}
	else if (landedOn.timesBuilt == 1) {
		rentOwed = landedOn.rentW1House;
	}
	else if (landedOn.timesBuilt == 2) {
		rentOwed = landedOn.rentW2House;
	}
	else if (landedOn.timesBuilt == 3) {
		rentOwed = landedOn.rentW3House;
	}
	else if (landedOn.timesBuilt == 4) {
		rentOwed = landedOn.rentW4House;
	}
	else if (landedOn.timesBuilt == 5) {
		rentOwed = landedOn.rentWHotel;
	}
	this->players.at(this->currentPlayer).money -= rentOwed; //No checks for negative money here-do this at end of turn
	this->players.at(landedOn.owner).money += rentOwed;
}

void Group::railRent(const propertyData& landedOn) {
	int rentOwed = 25;
	int ownedRails = this->players.at(landedOn.owner).ownedProperties("railroad");
	for (int i = 0; i < ownedRails - 1; i++) {
		rentOwed *= 2;
	}
	this->players.at(this->currentPlayer).money -= rentOwed;
	this->players.at(landedOn.owner).money += rentOwed;
}

void Group::utilityRent(const propertyData& landedOn, int rollOne, int rollTwo) {
	int rentOwed = 0;
	int ownedUtilities = this->players.at(landedOn.owner).ownedProperties("utility");
	if (ownedUtilities == 1) {
		rentOwed = 4 * (rollOne + rollTwo);
	}
	else if (ownedUtilities == 2) {
		rentOwed = 10 * (rollOne + rollTwo);
	}
	this->players.at(this->currentPlayer).money -= rentOwed;
	this->players.at(landedOn.owner).money += rentOwed;
}

bool Group::buyProperty(propertyData &property, bool confirmed) {
	if (this->players.at(this->pendingPlayer).money >= property.cost) {
		Player& buyer = this->players.at(this->pendingPlayer);
		bool buyProperty = confirmed; //CONFIRMATION FUNCTION GOES HERE REMEMBER THIS NOTE!!!!!
		if (buyProperty == true) {
			buyer.money -= property.cost;
			propertyData& garp = this->spaces->getPropertyData(property.spotID);
			buyer.addProperty(garp);
			this->purchasePending = false;
			this->pendingPlayer = -1;
			return true;
		}
	}
	this->purchasePending = false;
	this->pendingPlayer = -1;
	return false;
}
