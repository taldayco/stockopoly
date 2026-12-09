#pragma once
#include "group.h"
#include <SFML/Graphics.hpp>
#include "Button.h"
#include "GUI.h"

class Game {

friend class GUI;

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
		delete gui;
	}

	void playGame(); //Main game loop. Calls group.takeTurn() and checks for winner. Ends when a winner is found.

	int gameLoop(); //Continuously calls takeTurn() and checks for winner. Ends when one is found, and returns index

	void takeTurn(); //Calls group::takeTurn()
	int getWinner(); //Calls group::isGameOver() and returns the winner's index, or -1 if no winner yet.

	GUI* gui = nullptr;
private:
	
	Spaces* spaces;
	Deck* deck;
	Group* group;
};