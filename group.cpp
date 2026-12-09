#include "group.h"

//Plays a whole turn at once using the action methods-kept so the local GUI still works
void Group::takeTurn(int rollOne, int rollTwo) {
	if (!rollDice(rollOne, rollTwo)) {
		return;
	}
	if (pending == PENDING_BUY && !confirmBuy()) {
		declineBuy();
	}
	while (!rolled) {
		int die1 = Money::getRandom(1, 6);
		int die2 = Money::getRandom(1, 6);
		if (!rollDice(die1, die2)) {
			break;
		}
		if (pending == PENDING_BUY && !confirmBuy()) {
			declineBuy();
		}
	}
	endTurn();
}

bool Group::rollDice(int rollOne, int rollTwo) {
	if (rollOne < 1 || rollTwo < 1 || rollOne > 6 || rollTwo > 6) {
		return false;
	}
	if (rolled || pending != PENDING_NONE) {
		return false;
	}
	Player& current = players.at(currentPlayer);
	lastRollOne = rollOne;
	lastRollTwo = rollTwo;
	rolled = true;

	if (current.inJail != -1) {
		if (rollOne == rollTwo) {
			current.inJail = -1;
			current.getsExtraTurn = false;
		}
		else {
			current.inJail--;
			if (current.inJail == 0) {
				current.money -= 50;
				current.inJail = -1;
			}
			else {
				return true;
			}
		}
	}

	int prevSpace = current.space;
	current.space += rollOne + rollTwo;
	if (current.space / 40 > prevSpace / 40) {
		current.money += 200;
	}
	propertyData& landedOn = spaces->getPropertyData(current.space % 40);
	landOn(landedOn, rollOne, rollTwo);

	if (rollOne == rollTwo && current.getsExtraTurn && current.inJail == -1) {
		extraTurns++;
		if (extraTurns >= 3) {
			current.space = 10;
			current.inJail = 3;
		}
		else {
			rolled = false;
		}
	}
	return true;
}

void Group::landOn(propertyData& landedOn, int rollOne, int rollTwo) {
	Player& current = players.at(currentPlayer);
	if (landedOn.type == 1) {
		current.money -= landedOn.cost;
	}
	else if (landedOn.type == 2) {
		Card* chanceCard = gameDeck->drawChance();
		chanceCard->applyEffect(current.money, current.playerPortfolio);
	}
	else if (landedOn.type == 3) {
		Card* communityChestCard = gameDeck->drawCommunity();
		communityChestCard->applyEffect(current.money, current.playerPortfolio);
	}
	else if (landedOn.type == 5 || landedOn.type == 6 || landedOn.type == 7) {
		if (landedOn.owner == -1) {
			//Wait for confirmBuy or declineBuy instead of asking here-the server can't stop for input
			pending = PENDING_BUY;
			pendingSpot = landedOn.spotID;
		}
		else if (landedOn.owner != current.id) {
			if (landedOn.type == 6) {
				utilityRent(landedOn, rollOne, rollTwo);
			}
			else if (landedOn.type == 7) {
				railRent(landedOn);
			}
			else {
				payRent(landedOn);
			}
		}
	}
	else if (landedOn.type == 8) {
		current.getsExtraTurn = false;
		current.space = 10;
		current.inJail = 3;
	}
}

bool Group::confirmBuy() {
	if (pending != PENDING_BUY) {
		return false;
	}
	propertyData& property = spaces->getPropertyData(pendingSpot);
	if (!buyProperty(property)) {
		return false;
	}
	pending = PENDING_NONE;
	pendingSpot = -1;
	return true;
}

bool Group::declineBuy() {
	if (pending != PENDING_BUY) {
		return false;
	}
	pending = PENDING_NONE;
	pendingSpot = -1;
	return true;
}

bool Group::payJail() {
	Player& current = players.at(currentPlayer);
	if (current.inJail == -1 || rolled) {
		return false;
	}
	current.money -= 50;
	current.inJail = -1;
	return true;
}

bool Group::endTurn() {
	if (!rolled || pending != PENDING_NONE) {
		return false;
	}
	advancePlayer();
	return true;
}

void Group::advancePlayer() {
	players.at(currentPlayer).getsExtraTurn = true;
	rolled = false;
	extraTurns = 0;
	for (int i = 0; i < static_cast<int>(players.size()); i++) {
		currentPlayer = (currentPlayer + 1) % static_cast<int>(players.size());
		if (!isBankrupt(currentPlayer)) {
			return;
		}
	}
}

bool Group::buyStock(const string& ticker, int quantity) {
	if (pending != PENDING_NONE) {
		return false;
	}
	Player& current = players.at(currentPlayer);
	return current.playerPortfolio.buyShares(ticker, quantity, current.money);
}

bool Group::sellStock(const string& ticker, int quantity) {
	if (pending != PENDING_NONE) {
		return false;
	}
	Player& current = players.at(currentPlayer);
	return current.playerPortfolio.sellShares(ticker, quantity, current.money);
}

int Group::getCurrentPlayer() const {
	return currentPlayer;
}

int Group::getPlayerCount() const {
	return static_cast<int>(players.size());
}

const Player& Group::getPlayer(int index) const {
	return players.at(index);
}

const propertyData& Group::getSpace(int spotID) const {
	return spaces->getPropertyData(spotID);
}

PendingDecision Group::getPending() const {
	return pending;
}

int Group::getPendingSpot() const {
	return pendingSpot;
}

bool Group::hasRolled() const {
	return rolled;
}

int Group::getLastRollOne() const {
	return lastRollOne;
}

int Group::getLastRollTwo() const {
	return lastRollTwo;
}

bool Group::isBankrupt(int index) const {
	return players.at(index).money < 0;
}

int Group::isGameOver() {
	int losers = 0; //Tracks num of bankrupt losers
	for (int i = 0; i < static_cast<int>(this->players.size()); i++) {
		if (this->players.at(i).money < 0) {
			losers++; //Find losers
		}
	}
	if (losers == static_cast<int>(this->players.size()) - 1) {
		// One player remains
		for (int i = 0; i < static_cast<int>(this->players.size()); i++) {
			if (this->players.at(i).money >= 0) {
				return i; //Give winner
			}
		}
	}
	return -1; // No winner yet
}

void Group::auctionProperty(propertyData& property) { //Not finished
	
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

bool Group::buyProperty(propertyData &property) {
	if (this->players.at(this->currentPlayer).money >= property.cost) {
		this->players.at(this->currentPlayer).money -= property.cost;
		this->players.at(this->currentPlayer).addProperty(property);
		return true;
	}
	return false;
}
