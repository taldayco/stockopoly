#pragma once
#include "spaces.h"

class Player {
public:
	Player() {
		money = 1500;
	}
	
	void addProperty(int spotID); //Adds to player inventory, and updates monopoly tracker
	bool isMonopoly(string& color); //Returns true if player has monopoly on inputted color, checks mortgages too
	int ownedProperties(string& color); //Returns number of properties owned of inputted color
	void removeProperty(int spotID); //Removes property from player inventory, and updates monopoly tracker if necessary
private:
	int inJail; //Tracks jail status. 0 is not in jail, negative numbers indicate get out of jail free cards, and positive numbers indicate turns in jail-must pay $50 at 3
	int money; //current money
	vector<int> playerInventory; //Vector of spaces the player owns, tracked via ids. Used to be vector<Spaces>, but the copying
	//was deemed unnecessary by just tracking with ints
	int space; //Tracks current space
	Portfolio playerPortfolio; //Tracks the player's stock portfolio
	vector<int> monopolyTracker; //Tracks how many properties of each color the player owns. Indexes are as follows: 0-brown, 1-light blue, 2-pink, 3-orange, 4-red, 5-yellow, 6-green, 7-blue, 8-railroad, 9-utility.
	vector<bool> mortgageTracker; //May not be needed NOTE!!
};