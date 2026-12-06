#include "group.h"

void Group::takeTurn(int rollOne, int rollTwo) {
	if (rollOne < 1 || rollTwo < 1 || rollOne > 6 || rollTwo > 6) {
		cout << "Error: Invalid dice input. Please fix this" << endl;
		return;
	}
	this->players.at(this->currentPlayer).space += rollOne + rollTwo;
	propertyData landedOn = this->spaces->getPropertyData((this->players.at(this->currentPlayer).space) % 40);
	if (landedOn.type == 0) { //GO
		this->players.at(this->currentPlayer).money += landedOn.cost;
	}//Potential places for string return-could have an "event" that signals what happened, for GUI stuff
	else if (landedOn.type == 1) { //Tax
		this->players.at(this->currentPlayer).money -= landedOn.cost;
	}
	else if (landedOn.type == 2) { //Chance
		Card* chanceCard = this->gameDeck->drawChance();
		chanceCard->applyEffect(this->players.at(this->currentPlayer).money, this->players.at(this->currentPlayer).playerPortfolio);
	}
	else if (landedOn.type == 3) { //Community Chest
		Card* communityChestCard = this->gameDeck->drawCommunityChest();
		communityChestCard->applyEffect(this->players.at(this->currentPlayer).money, this->players.at(this->currentPlayer).playerPortfolio);
	}
	else if (landedOn.type == 4 || landedOn.type == -1) {
		//Jail/Just visiting or free parking space-Nothing happens
	}
	else if (landedOn.type == 5 || landedOn.type == 6 || landedOn.type == 7) {
		if (landedOn.owner == -1) {
			bool isBought = buyProperty(landedOn);
			if (isBought == false) {
				auctionProperty(landedOn);
			}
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
}

void Group::auctionProperty(const propertyData& property) { //Not finished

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

bool Group::buyProperty(const propertyData &property) {
	if (this->players.at(this->currentPlayer).money >= property.cost) {
		bool buyProperty = true; //CONFIRMATION FUNCTION GOES HERE REMEMBER THIS NOTE!!!!!
		if (buyProperty == true) {
			this->players.at(this->currentPlayer).money -= property.cost;
			this->players.at(this->currentPlayer).playerInventory.push_back(property.spotID);
			return true;
		}
	}
	return false;
}
