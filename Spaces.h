#pragma once
#include "libraries.h"

#include "Money.hpp"
#include "Portfolio.hpp"
#include "Deck.hpp"

//Things like timesBuilt aren't meant to be edited within the list, but within the player's Properties class or
//however i implement it later. (The data will be copied to the player's inventory)

//Data for buildable properties
struct propertyData {//May add to data as needed
	int spotID=0; //See README for spotID notes
	int type=0; //0 for go, 1 for taxes, 2 for chance, 3 for community chest, and 4 for jail. 5 for regular properties,
	//6 for utilities, and 7 for railroads. Free parking and just visiting have no
	//associated int, as they do nothing. 8 will be go to jail space. Drawn cards will probably have to be handled individually.... :(

	int cost=0; //If type is 0, add this number to their money. If type is 1, subtract this number from player's money.
	//Also, if type is 5-7, this is purchase cost. Mortgaging is half the property cost. Must pay mortgage plus 10% to unmortgage

	string name = ""; //Name of property, for displaying

	bool isMortgaged = false; //True if mortgaged-can't collect rent
	int buildCost=0; //Cost to build on property-not fixed accross all properties, but cost to build a house and a hotel is the same
	int baseRent=0; //base rent, usually low:
	//Utilities will have no baseRent, it is just dice roll multiplied by 4 or 10, if player has 1 or both utilities.
	//If it's a railroad, base is 25, and at two the rent is 50, at 3 100, and all 4 railroads rent is 200.
	int rentW1House=0;//rent with one house, two, etc.
	int rentW2House=0;
	int rentW3House=0;
	int rentW4House=0;
	int rentWHotel=0; //hotel cost
	int timesBuilt = 0; //Tracks how many improvements-0 is base, 1-4 is num houses, 5 is hotel.
	string color=""; //Tracks color of property. Lowercase. Ex: green

	int owner = -1; //If -1, is unowned. Otherwise, 0, 1, 2, etc. indicates the player who owns it.
};

//class for the data of the spots on the board.
class Spaces {
public:
	Spaces();

	propertyData& getPropertyData(int spotID) {
		return propertiesInOrder[spotID];
	}
private:
	vector<propertyData> propertiesInOrder;
};

