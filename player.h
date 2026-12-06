#pragma once
#include "spaces.h"

class Player {
public:
	Player(int id) {
		this->id = id;
		this->money = 1500;
		this->getsExtraTurn = true;
		this->space = 0;
		this->inJail = -1;
		for (int i = 0; i < 10; i++) {
			this->monopolyTracker.push_back(0);
		}
	}
	
	void addProperty(propertyData& property); //Adds to player inventory, and updates monopoly tracker
	bool isMonopoly(string color); //Returns true if player has monopoly on inputted color, checks mortgages too
	int ownedProperties(string color); //Returns number of properties owned of inputted color, also applies to utilities and rails
	void removeProperty(propertyData& property); //Removes property from player inventory, and updates monopoly tracker if necessary

	int space; //Tracks current space
	int inJail; //Tracks jail status. -1 is not in jail, counts down from 3 for number of turns in jail. If 0, must pay $50 to get out.
	int money; //current money
	bool getsExtraTurn; //Tracks if player can have an extra turn due to doubles-no extra turn if doubles rolled to get out of jail
	vector<int> playerInventory; //Vector of spaces the player owns, tracked via ids. Used to be vector<Spaces>, but the copying
	//was deemed unnecessary by just tracking with ints
	int id;//Player ID for tracking purposes

	Portfolio playerPortfolio; //Tracks the player's stock portfolio
	vector<int> monopolyTracker; //Tracks how many properties of each color the player owns. Indices are as follows: 0-brown, 1-light blue, 2-pink, 3-orange, 4-red, 5-yellow, 6-green, 7-blue, 8-railroad, 9-utility.
	vector<bool> mortgageTracker; //May not be needed NOTE!!
private:
	
};