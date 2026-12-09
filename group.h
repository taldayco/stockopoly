#pragma once
#include "player.h"

class GUI;

enum PendingDecision { PENDING_NONE = 0, PENDING_BUY };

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
		this->pending = PENDING_NONE;
		this->pendingSpot = -1;
		this->rolled = false;
		this->lastRollOne = 0;
		this->lastRollTwo = 0;
	}
	void takeTurn(int rollOne, int rollTwo); //Automatically takes turn for current player, and moves to next. Dice input required

	int isGameOver(); //Returns -1 if there is no winner, otherwise returns the index of the winning player.

	bool buyProperty(propertyData& property); //Checks if current player can buy property. Returns false if they can't afford it.
	void auctionProperty(propertyData& property); //Auction property for all players. NOT FINISHED!!!!!! NEED USER INTERACTION

	void payRent(const propertyData& landedOn);//Pays rent to owner of property automatically.
	void railRent(const propertyData& landedOn); //Pays rent to owner of railroad automatically.
	void utilityRent(const propertyData& landedOn, int rollOne, int rollTwo); //Pays rent to owner of utility automatically. Rent is based on dice roll and number of utilities owned.

	bool rollDice(int rollOne, int rollTwo);
	bool confirmBuy();
	bool declineBuy();
	bool payJail();
	bool endTurn();
	bool buyStock(const string& ticker, int quantity);
	bool sellStock(const string& ticker, int quantity);

	int getCurrentPlayer() const;
	int getPlayerCount() const;
	const Player& getPlayer(int index) const;
	const propertyData& getSpace(int spotID) const;
	PendingDecision getPending() const;
	int getPendingSpot() const;
	bool hasRolled() const;
	int getLastRollOne() const;
	int getLastRollTwo() const;
	bool isBankrupt(int index) const;

private:
	void landOn(propertyData& landedOn, int rollOne, int rollTwo);
	void advancePlayer();

	vector<Player> players; //Vector of players in game
	int currentPlayer; //Index of the current player in the vector
	Spaces* spaces; //Pointer to spaces object. This is a pointer so it can be shared between classes without memory costs
	Deck* gameDeck; //Pointer to deck object. This is a pointer so it can be shared between classes without memory costs
	int extraTurns; //Tracks extra turns a player has taken-used for doubles in a row. If 3, go to jail.
	PendingDecision pending;
	int pendingSpot;
	bool rolled;
	int lastRollOne;
	int lastRollTwo;
};
