#include "group.h"

void Group::takeTurn(int rollOne, int rollTwo) {
	if (rollOne < 1 || rollTwo < 1 || rollOne > 6 || rollTwo > 6) {
		cout << "Error: Invalid dice input. Please fix this" << endl;
		return;
	}
	this->players.at(this->currentPlayer).space += rollOne + rollTwo;
	propertyData landedOn = this->spaces->getPropertyData((this->players.at(this->currentPlayer).space) % 40);
	if (landedOn.type == 0) {
		this->players.at(this->currentPlayer).money += landedOn.cost;
	}
	else if (landedOn.type == 1) { //Potential places for string return-could have an "event" that signals what happened, for GUI stuff
		this->players.at(this->currentPlayer).money -= landedOn.cost;
	}
	else if (landedOn.type == 2) {
		//Chance card drawing goes here
	}
	else if (landedOn.type == 3) {
		//Community chest card drawing goes here
	}
	else if (landedOn.type == 4) {
		//Jail/Just visiting-Nothing happens
	}
	else if (landedOn.type == 5) {
		if (landedOn.owner == -1) {
			bool isBought = buyProperty(landedOn);
			if (isBought == false) {

			}
		}
	}
	else if (landedOn.type == 6) {
		//Utility
	}
	else if (landedOn.type == 7) {
		//Railroad
	}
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
