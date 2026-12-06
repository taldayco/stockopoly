#pragma once
#include "group.h"
#include <SFML/Graphics.hpp>
#include "Button.h"

class Game {
public:
	Game(int numPlayers = 2) {
		this->spaces = new Spaces();
		this->deck = new Deck();
		this->group = new Group(spaces, deck, numPlayers);
	}
	~Game() {
		delete spaces;
		delete deck;
		delete group;
	}

	void playGame(); //Main game loop. Calls group.takeTurn() and checks for winner. Ends when a winner is found.

private:
	Spaces* spaces;
	Deck* deck;
	Group* group;
};