#pragma once
#include "spaces.h"

class Player {
public:
	Player() {
		money = 1500;
	}
private:
	int inJail; //Tracks jail status. 0 is not in jail, negative numbers indicate get out of jail free cards, and positive numbers indicate turns in jail-must pay $50 at 3
	int money; //current money
	vector<int> playerInventory; //Vector of spaces the player owns, tracked via ids. Used to be vector<Spaces>, but the copying
	//was deemed unnecessary by just tracking with ints
	int space; //Tracks current space
};