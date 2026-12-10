#pragma once
#include "group.h"

class logicTests {
public:
	logicTests() {
		spacePtr = new Spaces();
		deckPtr = new Deck();
		testGroup = new Group(spacePtr, deckPtr, 2);
	}
	~logicTests() {
		delete  testGroup;
		delete spacePtr;
		delete deckPtr;
	}
	bool runTests(); //Returns true if all tests pass, prints what don't pass
private:
	bool testTurns(); //Simulates a turn, checks for expected money and space.
	bool testBuy(); //Simulates buying of a property, checks for expected inventory and space
	bool testBuild(); //Simulates building on a property, checks for expected money and timesBuilt
	bool testRent(); //Simulates landing on a built property, checks for expected money

	Group* testGroup;
	Spaces* spacePtr;
	Deck* deckPtr;
};