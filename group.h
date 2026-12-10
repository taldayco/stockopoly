#pragma once
#include "player.h"

class GUI;
class Game;
class LogicTests; //Forward declarations

class Group { //Manages the players

friend class GUI;
friend class Game;
friend class LogicTests;

public:
	Group(Spaces* spacePtr, Deck* deckPtr, int numPlayers = 2) {
		this->spaces = spacePtr;
		this->gameDeck = deckPtr;
		for (int i = 0; i < numPlayers; i++) {
			players.push_back(Player(i));
		}
		this->currentPlayer = 0;
		this->extraTurns = 0;
		this->pendingPlayer = -1;
	}
	void takeTurn(int rollOne, int rollTwo); //Automatically takes turn for current player, and moves to next. Dice input required
	void normalTurn(int rollOne, int rollTwo); //Turn logic for a normal turn. Reduces spaghetti in the takeTurn logic. Called by takeTurn

	void jailTurn(int rollOne, int rollTwo); //Turn logic for a player in jail. Reduces spaghetti in the takeTurn logic. Called by takeTurn

	int isGameOver(); //Returns -1 if there is no winner, otherwise returns the index of the winning player.

	bool buyProperty(propertyData& property, bool confirmed); //Checks if current player can buy property. If they can, asks for confirmation.
	//Returns false if they don't buy it or can't afford, and returns true if bought.
	void auctionProperty(propertyData& property); //Starts an auction for all players. Bids come in through auctionBid and auctionPullOut

	bool buildHouse(int spotID); //Builds a house on the property if possible. Returns true if successful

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
	bool auctionBid(int player);
	bool auctionPullOut(int player);
	bool proposeTrade(int toPlayer, int giveSpot, int wantSpot, int cash);
	bool acceptTrade(int player);
	bool rejectTrade(int player);
	bool sellHouse(int spotID);
	bool mortgageProperty(int spotID);
	bool unmortgageProperty(int spotID);

	int getCurrentPlayer() const;
	int getPlayerCount() const;
	const Player& getPlayer(int index) const;
	const propertyData& getSpace(int spotID) const;
	bool hasRolled() const;
	bool isBusy() const;
	bool isBankrupt(int index) const;

	int pendingPlayer; //Index of player who is pending a purchase
	propertyData pendingProperty;
	bool purchasePending = false;
	bool takeExtra = false;

	bool auctionPending = false;
	int auctionSpot = -1;
	int auctionBidAmount = 0;
	int auctionBidder = -1;
	int auctionTurn = -1;

	bool tradePending = false;
	int tradeFrom = -1;
	int tradeTo = -1;
	int tradeGiveSpot = -1;
	int tradeWantSpot = -1;
	int tradeCash = 0;

	int lastRollOne = 0;
	int lastRollTwo = 0;
	string lastCard;
private:
	void nextBidder();
	void finishAuction();
	bool ownsTradable(int player, int spotID) const;
	bool ownsSpot(int spotID) const;
	bool colorHasHouses(const string& color) const;
	bool colorHasMortgage(const string& color) const;
	bool isEvenBuild(const propertyData& changed, int change) const;

	vector<Player> players; //Vector of players in game
	int currentPlayer; //Index of the current player in the vector
	Spaces* spaces; //Pointer to spaces object. This is a pointer so it can be shared between classes without memory costs
	Deck* gameDeck; //Pointer to deck object. This is a pointer so it can be shared between classes without memory costs
	int extraTurns; //Tracks extra turns a player has taken-used for doubles in a row. If 3, go to jail.
	bool rolled = false;
	vector<bool> inAuction;
};
