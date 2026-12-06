#include "player.h"

void Player::addProperty(propertyData& property) {
	playerInventory.push_back(property.spotID);
	property.owner = this->id; //Transfer ownership
	if (property.color == "brown") {
		monopolyTracker[0]++;
	}
	else if (property.color == "teal") {
		monopolyTracker[1]++;
	}
	else if (property.color == "pink") {
		monopolyTracker[2]++;
	}
	else if (property.color == "orange") {
		monopolyTracker[3]++;
	}
	else if (property.color == "red") {
		monopolyTracker[4]++;
	}
	else if (property.color == "yellow") {
		monopolyTracker[5]++;
	}
	else if (property.color == "green") {
		monopolyTracker[6]++;
	}
	else if (property.color == "blue") {
		monopolyTracker[7]++;
	}
	else if (property.color == "railroad") {
		monopolyTracker[8]++;
	}
	else if (property.color == "utility") {
		monopolyTracker[9]++;
	}
	return;
}

bool Player::isMonopoly(string color) {
	if (color == "brown") {
		if (this->monopolyTracker[0] == 2) {
			return true;
		}
	}
	else if (color == "teal") {
		if (this->monopolyTracker[1] == 3) {
			return true;
		}
	}
	else if (color == "pink") {
		if (this->monopolyTracker[2] == 3) {
			return true;
		}
	}
	else if (color == "orange") {
		if (this->monopolyTracker[3] == 3) {
			return true;
		}
	}
	else if (color == "red") {
		if (this->monopolyTracker[4] == 3) {
			return true;
		}
	}
	else if (color == "yellow") {
		if (this->monopolyTracker[5] == 3) {
			return true;
		}
	}
	else if (color == "green") {
		if (this->monopolyTracker[6] == 3) {
			return true;
		}
	}
	else if (color == "blue") {
		if (this->monopolyTracker[7] == 2) {
			return true;
		}
	}
	return false;
}

int Player::ownedProperties(string color) {
	if (color == "brown") {
		return this->monopolyTracker[0];
	}
	else if (color == "teal") {
		return this->monopolyTracker[1];
	}
	else if (color == "pink") {
		return this->monopolyTracker[2];
	}
	else if (color == "orange") {
		return this->monopolyTracker[3];
	}
	else if (color == "red") {
		return this->monopolyTracker[4];
	}
	else if (color == "yellow") {
		return this->monopolyTracker[5];
	}
	else if (color == "green") {
		return this->monopolyTracker[6];
	}
	else if (color == "blue") {
		return this->monopolyTracker[7];
	}
	else if (color == "railroad") {
		return this->monopolyTracker[8];
	}
	else if (color == "utility") {
		return this->monopolyTracker[9];
	}
}

void Player::removeProperty(propertyData& property) {
	for (int i = 0; i < playerInventory.size(); i++) {
		if (playerInventory[i] == property.spotID) {
			playerInventory.erase(playerInventory.begin() + i);
			break;
		}
	}
	property.owner = -1; //Set property to unowned

	if (property.color == "brown") {
		monopolyTracker[0]--;
	}
	else if (property.color == "teal") {
		monopolyTracker[1]--;
	}
	else if (property.color == "pink") {
		monopolyTracker[2]--;
	}
	else if (property.color == "orange") {
		monopolyTracker[3]--;
	}
	else if (property.color == "red") {
		monopolyTracker[4]--;
	}
	else if (property.color == "yellow") {
		monopolyTracker[5]--;
	}
	else if (property.color == "green") {
		monopolyTracker[6]--;
	}
	else if (property.color == "blue") {
		monopolyTracker[7]--;
	}
	else if (property.color == "railroad") {
		monopolyTracker[8]--;
	}
	else if (property.color == "utility") {
		monopolyTracker[9]--;
	}
}
