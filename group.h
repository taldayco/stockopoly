#pragma once
#include "player.h"

class Group { //Manages the players
public:
	Group(Spaces* spacePtr, int numPlayers = 2) {
		this->spaces = spacePtr;
		for (int i = 0; i < numPlayers; i++) {
			players.push_back(Player());
		}
	}
	void takeTurn(int rollOne, int rollTwo); //Automatically takes turn for current player, and moves to next. Dice input required
	bool buyProperty(const Spaces &property); //Checks if current player can buy property. If they can, asks for confirmation.
	//Returns false if they don't buy it or can't afford, and returns true if bought. NOT FINISHED!!!!!!

	//BUYPROPERTY NOT FINISHED-NEED USER INTERACTION

	void auctionProperty(const Spaces& property); //Auction property for all players. NOT FINISHED!!!!!! NEED USER INTERACTION
private:
	vector<Player> players; //Vector of players in game
	int currentPlayer; //Index of the current player in the vector
	Spaces* spaces; //Pointer to spaces object. This is a pointer so it can be shared between classes without memory costs
};