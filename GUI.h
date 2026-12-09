//Priscilla Gomez

#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "Button.h"
#include "libraries.h"
#include <cstdlib>
#include <ctime>
#include <sstream>

class Game;
class Group;

class GUI
{
	friend class Group;
	friend class Game;
public:
	GUI(Game& game, sf::RenderWindow& window, const sf::Font& font, Button& menuButton);

	bool turn(); //initially only allows for roll dice, after dice is rolled, allow for build, look at stocks, initate trade, jail if needed to pay


private:
	void playersprite(); //moves with dice roll

	void locations();

	void house(); //sprites

	void diceroll();

	void buy();

	void jail();

	void pause();

	void stockmenu(); //for stocks: menus for 4 tickers and how much they'd want to sell/ buy

	void auction(); //bid, increase bid, pullout bid

	bool pressedbutton(Button& button);

	Game& game;
	sf::RenderWindow& window;
	const sf::Font& font;

	Button& menubutton;
	Button buypropertybutton;
	Button notbuypropertybutton;
	Button rollbutton;
	Button buildbutton;
	Button buildSelectionButton;
	Button endbutton;
	Button jailbutton;
	Button nextbutton;
	Button buystockbutton;
	Button sellstockbutton;
	Button bidbutton;
	Button pulloutbutton;

	sf::Vector2f spots[40]; //where each board space is on screen
	int houses[40] = {};    //houses on each space (5 = hotel)


	int buildSelection = 0;

	int player = 0;         //player whose turn is shown
	int dice1 = 0;
	int dice2 = 0;
	bool rolled = false;
	bool gotomenu = false;
	bool bidding = false;      //if in auction mode
	int stockindex = 0;     //which of the 4 tickers is shown
};