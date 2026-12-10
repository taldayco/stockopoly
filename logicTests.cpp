#include "logicTests.h"

bool logicTests::runTests()
{
	bool passed = true;
	passed = testTurns() && passed;
	passed = testBuy() && passed;
	passed = testBuild() && passed;
	passed = testRent() && passed;
	return passed;
}

bool logicTests::testTurns()
{
	this->testGroup->rollDice(4, 4);
	if (testGroup->getPlayer(0).space != 8 || testGroup->getPlayer(0).money != 1500 || testGroup->getPlayer(0).inJail != false || testGroup->extraTurns != 1) {
		cout << "Test turns failed!" << endl;
		return false;
	}
	return true;
}

bool logicTests::testBuy()
{
	testGroup->pendingPlayer = 0;
	this->testGroup->buyProperty(this->testGroup->getSpace(1), true);
	if (testGroup->getPlayer(0).money != 1500 - testGroup->getSpace(1).price || testGroup->getSpace(1).owner != 0 || testGroup->getPlayer(0).properties.size() != 1) {
		cout << "Test buy failed!" << endl;
		return false;
	}
	return true;
}

bool logicTests::testBuild()
{
	testGroup->getPlayer(0).monopolyTracker[0] = 2; //Pretend they have a monopoly on brown
	this->testGroup->buildHouse(1);
	if(testGroup->getPlayer(0).money!=1440-testGroup->getSpace(1).houseCost || testGroup->getSpace(1).timesBuilt != 1) {
		cout << "Test build failed!" << endl;
		return false;
	}
	return true;
}

bool logicTests::testRent()
{
	testGroup->getPlayer(1).space = 1;
	this->testGroup->payRent(this->testGroup->getSpace(1));
	if (testGroup->getPlayer(1).money != 1500 - testGroup->getSpace(1).baseRent || testGroup->getPlayer(0).money != 1390 + 10) {
		cout << "Test rent failed!" << endl;
		return false;
	}
	return true;
}
