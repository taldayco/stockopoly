#include "group.h"

const int BID_STEP = 10;

void Group::takeTurn(int rollOne, int rollTwo) {
	if (rollOne < 1 || rollTwo < 1 || rollOne > 6 || rollTwo > 6) {
		cout << "Error: Invalid dice input. Please fix this" << endl;
		return;
	}
	this->lastRollOne = rollOne;
	this->lastRollTwo = rollTwo;
	this->rolled = true;
	this->takeExtra = false;
	this->lastCard = "";
	if (this->players.at(this->currentPlayer).inJail == -1) {
		this->normalTurn(rollOne, rollTwo);
		return;
	}
	else {
		this->jailTurn(rollOne, rollTwo);
		return;
	}
}

void Group::normalTurn(int rollOne, int rollTwo) {
	if (rollOne == rollTwo && extraTurns == 2 && this->players.at(this->currentPlayer).getsExtraTurn == true) {
		//Third doubles in a row-go to jail without moving
		this->players.at(this->currentPlayer).space = 10;
		this->players.at(this->currentPlayer).inJail = 3;
		return;
	}
	int prevSpace = this->players.at(this->currentPlayer).space;
	this->players.at(this->currentPlayer).space += rollOne + rollTwo;
	propertyData landedOn = this->spaces->getPropertyData((this->players.at(this->currentPlayer).space) % 40);
	
	int n1 = prevSpace / 40; //Int division of prev-check if player passed GO
	int n2 = (this->players.at(this->currentPlayer).space) / 40; //Int division of after
	//If n2 > n1, the player passed a multiple of 40, meaning they passed GO!
	if (n2 > n1) { //True if player passed GO or landed on it.
		this->players.at(this->currentPlayer).money += 200;
	}
	//Potential places for string return-could have an "event" that signals what happened, for GUI stuff
	if (landedOn.type == 1) { //Tax
		this->players.at(this->currentPlayer).money -= landedOn.cost;
	}
	else if (landedOn.type == 2) { //Chance
		Card* chanceCard = this->gameDeck->drawChance();
		this->lastCard = "Chance: " + chanceCard->getDescription();
		chanceCard->applyEffect(this->players.at(this->currentPlayer).money, this->players.at(this->currentPlayer).playerPortfolio);
	}
	else if (landedOn.type == 3) { //Community Chest
		Card* communityChestCard = this->gameDeck->drawCommunity();
		this->lastCard = "Community Chest: " + communityChestCard->getDescription();
		communityChestCard->applyEffect(this->players.at(this->currentPlayer).money, this->players.at(this->currentPlayer).playerPortfolio);
	}
	else if (landedOn.type == 4 || landedOn.type == -1) {
		//Jail/Just visiting or free parking space-Nothing happens
	}
	else if (landedOn.type == 5 || landedOn.type == 6 || landedOn.type == 7) {
		if (landedOn.owner == -1) {
			this->pendingPlayer = this->currentPlayer;
			this->pendingProperty = landedOn;
			this->purchasePending = true;
		}
		else if (landedOn.owner == this->currentPlayer) {
			//Own property-nothing happens
		}
		else if (landedOn.isMortgaged) {
			//Mortgaged-no rent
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
	else if (landedOn.type == 8) {
		//Go to jail space
		this->players.at(this->currentPlayer).getsExtraTurn = false;
		this->players.at(this->currentPlayer).space = 10; //Sprite movement logic could go here-or could just track before location and after and move sprite then
		this->players.at(this->currentPlayer).inJail = 3;
	}

	if (this->players.at(this->currentPlayer).money < 0) {
		//Bankruptcy
		//Button to declare bankruptcy or try to get out via trading/selling homes/mortgaging
	}
	if ((rollOne == rollTwo) && this->players.at(this->currentPlayer).getsExtraTurn == true) { //Added check for jail status to prevent moving after being sent to jail
		//Extra turn
		extraTurns++;
		this->takeExtra = true; //Extra turn is already automatically taken through GUI loop-can remove later maybe
		return;
	}
}

void Group::jailTurn(int rollOne, int rollTwo) {
	if (rollOne == rollTwo) {
		this->players.at(this->currentPlayer).inJail = -1;
		this->players.at(this->currentPlayer).getsExtraTurn = false;
		this->normalTurn(rollOne, rollTwo);
		return;
	}
	else {
		this->players.at(this->currentPlayer).inJail--;
		if (this->players.at(this->currentPlayer).inJail == 0) {
			this->players.at(this->currentPlayer).money -= 50;
			this->players.at(this->currentPlayer).inJail = -1;
			this->normalTurn(rollOne, rollTwo);
			return;
		}
	}
}

bool Group::rollDice(int rollOne, int rollTwo) {
	if (rollOne < 1 || rollTwo < 1 || rollOne > 6 || rollTwo > 6) {
		return false;
	}
	if (this->hasRolled() || this->isBusy()) {
		return false;
	}
	this->takeTurn(rollOne, rollTwo);
	return true;
}

bool Group::confirmBuy() {
	if (!this->purchasePending) {
		return false;
	}
	propertyData& property = this->spaces->getPropertyData(this->pendingProperty.spotID);
	if (this->players.at(this->pendingPlayer).money < property.cost) {
		return false;
	}
	return this->buyProperty(property, true);
}

bool Group::declineBuy() {
	if (!this->purchasePending) {
		return false;
	}
	propertyData& property = this->spaces->getPropertyData(this->pendingProperty.spotID);
	this->purchasePending = false;
	this->pendingPlayer = -1;
	this->auctionProperty(property);
	return true;
}

bool Group::payJail() {
	Player& current = this->players.at(this->currentPlayer);
	if (current.inJail == -1 || this->rolled || this->isBusy() || current.money < 50) {
		return false;
	}
	current.money -= 50;
	current.inJail = -1;
	return true;
}

bool Group::endTurn() {
	if (!this->hasRolled() || this->isBusy()) {
		return false;
	}
	this->players.at(this->currentPlayer).getsExtraTurn = true; //Reset if their turn proceeded normally
	this->rolled = false;
	this->takeExtra = false;
	this->lastCard = "";
	extraTurns = 0;
	for (int i = 0; i < this->players.size(); i++) {
		this->currentPlayer++;
		if (this->currentPlayer >= this->players.size()) {
			this->currentPlayer = 0;
		}
		if (!this->isBankrupt(this->currentPlayer)) {
			break;
		}
	}
	return true;
}

bool Group::buyStock(const string& ticker, int quantity) {
	if (this->isBusy()) {
		return false;
	}
	Player& current = this->players.at(this->currentPlayer);
	return current.playerPortfolio.buyShares(ticker, quantity, current.money);
}

bool Group::sellStock(const string& ticker, int quantity) {
	if (this->isBusy()) {
		return false;
	}
	Player& current = this->players.at(this->currentPlayer);
	return current.playerPortfolio.sellShares(ticker, quantity, current.money);
}

void Group::auctionProperty(propertyData& property) {
	this->auctionPending = true;
	this->auctionSpot = property.spotID;
	this->auctionBidAmount = 0;
	this->auctionBidder = -1;
	this->inAuction.clear();
	for (int i = 0; i < this->players.size(); i++) {
		this->inAuction.push_back(!this->isBankrupt(i));
	}
	this->auctionTurn = this->currentPlayer;
	this->nextBidder();
}

bool Group::auctionBid(int player) {
	if (!this->auctionPending || player != this->auctionTurn) {
		return false;
	}
	if (this->players.at(player).money < this->auctionBidAmount + BID_STEP) {
		return false;
	}
	this->auctionBidAmount += BID_STEP;
	this->auctionBidder = player;
	this->nextBidder();
	return true;
}

bool Group::auctionPullOut(int player) {
	if (!this->auctionPending || player != this->auctionTurn) {
		return false;
	}
	this->inAuction.at(player) = false;
	this->nextBidder();
	return true;
}

void Group::nextBidder() {
	int remaining = 0;
	for (int i = 0; i < this->inAuction.size(); i++) {
		if (this->inAuction.at(i)) {
			remaining++;
		}
	}
	if (remaining == 0 || (remaining == 1 && this->auctionBidder != -1)) {
		this->finishAuction();
		return;
	}
	do {
		this->auctionTurn = (this->auctionTurn + 1) % this->players.size();
	} while (!this->inAuction.at(this->auctionTurn));
}

void Group::finishAuction() {
	if (this->auctionBidder != -1) {
		propertyData& property = this->spaces->getPropertyData(this->auctionSpot);
		this->players.at(this->auctionBidder).money -= this->auctionBidAmount;
		this->players.at(this->auctionBidder).addProperty(property);
	}
	this->auctionPending = false;
	this->auctionTurn = -1;
}

bool Group::ownsTradable(int player, int spotID) const {
	if (spotID == -1) {
		return true;
	}
	if (spotID < 0 || spotID >= 40) {
		return false;
	}
	const propertyData& property = this->spaces->getPropertyData(spotID);
	return property.owner == player && !this->colorHasHouses(property.color);
}

bool Group::proposeTrade(int toPlayer, int giveSpot, int wantSpot, int cash) {
	if (this->isBusy() || toPlayer < 0 || toPlayer >= this->players.size()) {
		return false;
	}
	if (toPlayer == this->currentPlayer || this->isBankrupt(toPlayer)) {
		return false;
	}
	if (giveSpot == -1 && wantSpot == -1) {
		return false;
	}
	if (!this->ownsTradable(this->currentPlayer, giveSpot) || !this->ownsTradable(toPlayer, wantSpot)) {
		return false;
	}
	if ((cash > 0 && cash > this->players.at(this->currentPlayer).money) || (cash < 0 && -cash > this->players.at(toPlayer).money)) {
		return false;
	}
	this->tradePending = true;
	this->tradeFrom = this->currentPlayer;
	this->tradeTo = toPlayer;
	this->tradeGiveSpot = giveSpot;
	this->tradeWantSpot = wantSpot;
	this->tradeCash = cash;
	return true;
}

bool Group::acceptTrade(int player) {
	if (!this->tradePending || player != this->tradeTo) {
		return false;
	}
	Player& from = this->players.at(this->tradeFrom);
	Player& to = this->players.at(this->tradeTo);
	if (this->tradeGiveSpot != -1) {
		propertyData& give = this->spaces->getPropertyData(this->tradeGiveSpot);
		from.removeProperty(give);
		to.addProperty(give);
	}
	if (this->tradeWantSpot != -1) {
		propertyData& want = this->spaces->getPropertyData(this->tradeWantSpot);
		to.removeProperty(want);
		from.addProperty(want);
	}
	from.money -= this->tradeCash;
	to.money += this->tradeCash;
	this->tradePending = false;
	return true;
}

bool Group::rejectTrade(int player) {
	if (!this->tradePending || (player != this->tradeTo && player != this->tradeFrom)) {
		return false;
	}
	this->tradePending = false;
	return true;
}

bool Group::ownsSpot(int spotID) const {
	if (this->isBusy() || spotID < 0 || spotID >= 40) {
		return false;
	}
	return this->spaces->getPropertyData(spotID).owner == this->currentPlayer;
}

bool Group::colorHasHouses(const string& color) const {
	for (int i = 0; i < 40; i++) {
		const propertyData& property = this->spaces->getPropertyData(i);
		if (property.type == 5 && property.color == color && property.timesBuilt > 0) {
			return true;
		}
	}
	return false;
}

bool Group::colorHasMortgage(const string& color) const {
	for (int i = 0; i < 40; i++) {
		const propertyData& property = this->spaces->getPropertyData(i);
		if (property.type == 5 && property.color == color && property.isMortgaged) {
			return true;
		}
	}
	return false;
}

bool Group::isEvenBuild(const propertyData& changed, int change) const {
	int lowest = 5;
	int highest = 0;
	for (int i = 0; i < 40; i++) {
		const propertyData& property = this->spaces->getPropertyData(i);
		if (property.type != 5 || property.color != changed.color) {
			continue;
		}
		int houses = property.timesBuilt;
		if (property.spotID == changed.spotID) {
			houses += change;
		}
		lowest = houses < lowest ? houses : lowest;
		highest = houses > highest ? houses : highest;
	}
	return highest - lowest <= 1;
}

bool Group::buildHouse(int spotID) {
	if (!this->ownsSpot(spotID)) {
		return false;
	}
	propertyData& property = this->spaces->getPropertyData(spotID);
	Player& current = this->players.at(this->currentPlayer);
	if (property.type != 5 || property.timesBuilt >= 5) {
		return false;
	}
	if (this->colorHasMortgage(property.color) || !this->isEvenBuild(property, 1)) {
		return false;
	}
	if (!current.isMonopoly(property.color) || current.money < property.buildCost) {
		return false;
	}
	current.money -= property.buildCost;
	property.timesBuilt++;
	return true;
}

bool Group::sellHouse(int spotID) {
	if (!this->ownsSpot(spotID)) {
		return false;
	}
	propertyData& property = this->spaces->getPropertyData(spotID);
	if (property.timesBuilt == 0 || !this->isEvenBuild(property, -1)) {
		return false;
	}
	property.timesBuilt--;
	this->players.at(this->currentPlayer).money += property.buildCost / 2;
	return true;
}

bool Group::mortgageProperty(int spotID) {
	if (!this->ownsSpot(spotID)) {
		return false;
	}
	propertyData& property = this->spaces->getPropertyData(spotID);
	if (property.isMortgaged || this->colorHasHouses(property.color)) {
		return false;
	}
	property.isMortgaged = true;
	this->players.at(this->currentPlayer).money += property.cost / 2;
	return true;
}

bool Group::unmortgageProperty(int spotID) {
	if (!this->ownsSpot(spotID)) {
		return false;
	}
	propertyData& property = this->spaces->getPropertyData(spotID);
	Player& current = this->players.at(this->currentPlayer);
	if (!property.isMortgaged || current.money < property.cost / 2) {
		return false;
	}
	property.isMortgaged = false;
	current.money -= property.cost / 2;
	return true;
}

int Group::getCurrentPlayer() const {
	return this->currentPlayer;
}

int Group::getPlayerCount() const {
	return this->players.size();
}

const Player& Group::getPlayer(int index) const {
	return this->players.at(index);
}

const propertyData& Group::getSpace(int spotID) const {
	return this->spaces->getPropertyData(spotID);
}

bool Group::hasRolled() const {
	return this->rolled && !this->takeExtra;
}

bool Group::isBusy() const {
	return this->purchasePending || this->auctionPending || this->tradePending;
}

bool Group::isBankrupt(int index) const {
	return this->players.at(index).money < 0;
}

int Group::isGameOver() {
	int losers = 0; //Tracks num of bankrupt losers
	for (int i = 0; i < this->players.size(); i++) {
		if (this->players.at(i).money < 0) {
			losers++; //Find losers
		}
	}
	if (losers == this->players.size() - 1) {
		// One player remains
		for (int i = 0; i < this->players.size(); i++) {
			if (this->players.at(i).money >= 0) {
				return i; //Give winner
			}
		}
	}
	return -1; // No winner yet
}

void Group::payRent(const propertyData& landedOn) {
	int rentOwed = 0;
	if (landedOn.timesBuilt == 0) {
		rentOwed = landedOn.baseRent;
		if (this->players.at(landedOn.owner).isMonopoly(landedOn.color) == true && !this->colorHasMortgage(landedOn.color)) {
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

bool Group::buyProperty(propertyData &property, bool confirmed) {
	if (this->players.at(this->pendingPlayer).money >= property.cost) {
		Player& buyer = this->players.at(this->pendingPlayer);
		bool buyProperty = confirmed;
		if (buyProperty == true) {
			buyer.money -= property.cost;
			propertyData& garp = property;
			buyer.addProperty(garp);
			this->purchasePending = false;
			this->pendingPlayer = -1;
			return true;
		}
	}
	this->purchasePending = false;
	this->pendingPlayer = -1;
	return false;
}
