#pragma once
#include "player.h"

class GUI;
class Game;

class Group { //Manages the players

friend class GUI;
friend class Game;

public:
	Group(Spaces* spacePtr, Deck* deckPtr, int numPlayers = 2) {
		this->spaces = spacePtr;
		this->gameDeck = deckPtr;
		for (int i = 0; i < numPlayers; i++) {
			players.push_back(Player(i));
		}
		this->currentPlayer = 0;
		this->extraTurns = 0;
	}
	void takeTurn(int rollOne, int rollTwo); //Automatically takes turn for current player, and moves to next. Dice input required
	void normalTurn(int rollOne, int rollTwo); //Turn logic for a normal turn. Reduces spaghetti in the takeTurn logic. Called by takeTurn

	void jailTurn(int rollOne, int rollTwo); //Turn logic for a player in jail. Reduces spaghetti in the takeTurn logic. Called by takeTurn
	//NEEDS USER INTERACTION

	int isGameOver(); //Returns -1 if there is no winner, otherwise returns the index of the winning player.

	bool buyProperty(propertyData& property, bool confirmed); //Checks if current player can buy property. If they can, asks for confirmation.
	//Returns false if they don't buy it or can't afford, and returns true if bought. NOT FINISHED!!!!!!
	void auctionProperty(propertyData& property); //Auction property for all players. NOT FINISHED!!!!!! NEED USER INTERACTION
	//BUYPROPERTY & AUCTION NOT FINISHED-NEED USER INTERACTION

	void payRent(const propertyData& landedOn);//Pays rent to owner of property automatically.
	void railRent(const propertyData& landedOn); //Pays rent to owner of railroad automatically.
	void utilityRent(const propertyData& landedOn, int rollOne, int rollTwo); //Pays rent to owner of utility automatically. Rent is based on dice roll and number of utilities owned.

	int pendingPlayer; //Index of player who is pending a purchase
	propertyData pendingProperty;
	bool purchasePending = false;
	bool takeExtra = false;
private:
	vector<Player> players; //Vector of players in game
	int currentPlayer; //Index of the current player in the vector
	Spaces* spaces; //Pointer to spaces object. This is a pointer so it can be shared between classes without memory costs
	Deck* gameDeck; //Pointer to deck object. This is a pointer so it can be shared between classes without memory costs
	int extraTurns; //Tracks extra turns a player has taken-used for doubles in a row. If 3, go to jail.
};