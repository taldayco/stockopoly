//Priscilla Gomez

//prompted ai to debug code using error list and in developing framework for a button locations function

#include "GUI.h"
#include "game.h"

GUI::GUI(Game& game, sf::RenderWindow& window, const sf::Font& font, Button& menuButton)
	: game(game),
	window(window),
	font(font),
	menubutton(menuButton),
	rollbutton(font, "Roll", 32, { 300.f, 700.f }),
	buypropertybutton(font, "Buy Property", 28, { 400.f, 650.f }),
	notbuypropertybutton(font, "Don't Buy", 28, { 500.f, 650.f }),
	buildSelectionButton(font, "Next Property", 28, { 500.f, 600.f }),
	buildbutton(font, "Build", 32, { 400.f, 700.f }),
	endbutton(font, "End Turn", 32, { 500.f, 700.f }),
	jailbutton(font, "Pay Jail", 32, { 600.f, 500.f }),
	nextbutton(font, "Next", 32, { 700.f, 700.f }),
	buystockbutton(font, "Buy Stock", 28, { 800.f, 700.f }),
	sellstockbutton(font, "Sell Stock", 28, { 950.f, 700.f }),
	bidbutton(font, "Bid", 32, { 700.f, 600.f }),
	pulloutbutton(font, "Pull Out", 32, { 800.f, 600.f })
{
	std::srand(static_cast<unsigned int>(std::time(nullptr)));
	locations();
}

bool GUI::turn() //initially only allows for roll dice, after dice is rolled, allow for build, look at stocks, initate trade, jail if needed to pay
{
	house();
	playersprite();

	if (bidding)
	{
		auction();
	}

	else if (!rolled)
	{
		player = game.group->currentPlayer;

		jail();

		if (game.group->players.at(player).inJail != 1) //last jail turn has to pay first
		{
			diceroll();
		}
	}

	else //allow for building and looking at stocks
	{
		//Made with help from AI
		if (game.group->purchasePending) {
			// Handle pending purchase
			sf::Text prompt(
				font,
				"Buy property for $" +
				std::to_string(
					game.group->pendingProperty.cost) +
				"?",
				28);

			prompt.setPosition({ 350.f, 600.f });
			window.draw(prompt);

			const bool clickedBuy = pressedbutton(buypropertybutton);

			const bool clickedNotBuy = pressedbutton(notbuypropertybutton);

			if (clickedBuy)
			{
				game.group->buyProperty(
					game.group->pendingProperty,
					true);
			}
			else if (clickedNotBuy)	
			{
				game.group->purchasePending = false;
				game.group->pendingPlayer = -1;
				auction();
			}
		}
		else {
			buy();

			stockmenu();

			if (pressedbutton(endbutton))
			{
				rolled = false;
			}
		}
	}

	playersprite();

	if (dice1 > 0)
	{
		std::ostringstream diceStr;
		diceStr << "Dice: " << dice1 << " + " << dice2;

		sf::Text diceText(font, diceStr.str(), 36);

		diceText.setPosition({ 520.f, 300.f });

		window.draw(diceText);
	}

	//show whose turn and their money
	std::ostringstream infostring;

	infostring << "Player " << player + 1 << "   $" << game.group->players.at(player).money;

	sf::Text info(font, infostring.str(), 36);

	info.setPosition({ 480.f, 200.f });

	window.draw(info);

	if (gotomenu)//menu
	{
		gotomenu = false;

		return false;
	}

	return true;
}

void GUI::playersprite() //moves with dice roll
{
	//Made with help from AI, but I had to debug it and make it work with the new board layout and player colors. It now works correctly.
	const sf::Color colors[2] =
	{
		sf::Color::Red,
		sf::Color::Blue
	};

	for (std::size_t i = 0;
		i < game.group->players.size();
		++i)
	{
		sf::CircleShape playerSprite(12.f);

		playerSprite.setOrigin({ 12.f, 12.f });
		playerSprite.setFillColor(colors[i % 2]);

		const int space =
			game.group->players.at(i).space % 40;

		playerSprite.setPosition(spots[space]);

		window.draw(playerSprite);
	}
}

void GUI::locations() //marks locations for sprites
{
	////board is split into 11 x 11 squares, GO is bottom right
	//float w = window.getSize().x / 11.f;
	//float h = window.getSize().y / 11.f;

	//for (int i = 0; i <= 10; i++)
	//{
	//	spots[i] = { (10 - i) * w, 10 * h };                //bottom row, going left
	//	spots[(10 + i) % 40] = { 0.f, (10 - i) * h };       //left side, going up
	//	spots[(20 + i) % 40] = { i * w, 0.f };              //top row, going right
	//	spots[(30 + i) % 40] = { 10 * w, i * h };           //right side, going down
	//}
	//for (int i = 0; i < 40; i++)
	//{
	//	spots[i] += { w / 2.f - 12.f, h / 2.f - 12.f };     //center of the square
	//}

	//I'm going to have to manually create the vector. Used screen ruler for measurements
	//since the loop stuff was really inconsistent
	// Space 0: GO
	spots[0] = { 230.f, 830.f };

	// Spaces 1-10: left side, moving upward
	spots[1] = { 230.f, 745.f };
	spots[2] = { 230.f, 681.f };
	spots[3] = { 230.f, 617.f };
	spots[4] = { 230.f, 553.f };
	spots[5] = { 230.f, 489.f };
	spots[6] = { 230.f, 425.f };
	spots[7] = { 230.f, 361.f };
	spots[8] = { 230.f, 297.f };
	spots[9] = { 230.f, 233.f };
	spots[10] = { 230.f, 110.f };

	// Spaces 11-20: top side, moving right
	spots[11] = { 330.f, 110.f };
	spots[12] = { 400.f, 110.f };
	spots[13] = { 470.f, 110.f };
	spots[14] = { 530.f, 110.f };
	spots[15] = { 602.f, 110.f };
	spots[16] = { 674.f, 110.f };
	spots[17] = { 736.f, 110.f };
	spots[18] = { 800.f, 110.f };
	spots[19] = { 863.f, 110.f };
	spots[20] = { 960.f, 110.f };

	// Spaces 21-30: right side, moving downward
	spots[21] = { 960.f, 220.f };
	spots[22] = { 960.f, 282.f };
	spots[23] = { 960.f, 344.f };
	spots[24] = { 960.f, 406.f };
	spots[25] = { 960.f, 485.f };
	spots[26] = { 960.f, 554.f };
	spots[27] = { 960.f, 622.f };
	spots[28] = { 960.f, 690.f };
	spots[29] = { 960.f, 750.f };
	spots[30] = { 960.f, 850.f };

	// Spaces 31-39: bottom side, moving left
	spots[31] = { 865.f, 850.f };
	spots[32] = { 800.f, 850.f };
	spots[33] = { 733.f, 850.f };
	spots[34] = { 670.f, 850.f };
	spots[35] = { 600.f, 850.f };
	spots[36] = { 530.f, 850.f };
	spots[37] = { 470.f, 850.f };
	spots[38] = { 400.f, 850.f };
	spots[39] = { 335.f, 850.f };
}

void GUI::house() //sprites
{
	//make house sprites to be placed 
	for (int i = 0; i < 40; i++)
	{
		for (int j = 0; j < game.group->spaces->getPropertyData(i).timesBuilt; j++)
		{
			sf::RectangleShape houseSprite({ 10.f, 10.f });

			if (game.group->spaces->getPropertyData(i).timesBuilt == 5) //5 = hotel
			{
				houseSprite.setFillColor(sf::Color::Red);
			}

			else
			{
				houseSprite.setFillColor(sf::Color::Green);
			}

			houseSprite.setPosition(spots[i] + sf::Vector2f(j * 12.f - 20.f, -20.f));

			window.draw(houseSprite);
		}
	}
}

void GUI::diceroll() //rolls number then makes dice appear
{
	if (!pressedbutton(rollbutton))
	{
		return;
	}

	//generate number 1 through 6

	dice1 = rand() % 6 + 1;
	dice2 = rand() % 6 + 1;

	game.group-> takeTurn(dice1, dice2);

	rolled = true;
}

//void GUI::buy() //buy house function
//{
//	//popup option in turn
//	if (!pressedbutton(buildbutton))
//	{	
//		return;
//	}
//
//
//	int spot = game.group->players.at(player).space % 40;
//
//	propertyData property = game.group->spaces->getPropertyData(spot);
//
//
//	//if chosen then money is reduced
//	if (property.type == 5 && houses[spot] < 5 && game.group->players.at(player).money >= property.buildCost)
//	{
//		game.group->players.at(player).money -= property.buildCost;
//
//		//house sprite placed on board png
//		houses[spot]++;
//	}
//}

void GUI::buy()
{
	int num;
	if (this->game.group->currentPlayer == 0) {
		num = this->game.group->players.size() - 1;
	}
	else {
		num = this->game.group->currentPlayer - 1; //Run house code with previous player:
	} //The house code runs AFTER a player's turn

	Player& currentPlayer = game.group->players.at(num);

	std::vector<int> buildableSpots;

	for (int spotID : currentPlayer.playerInventory)
	{
		propertyData& property =
			game.group->spaces->getPropertyData(spotID);

		if (property.type == 5 &&
			property.owner == player )
		{
			buildableSpots.push_back(spotID);
		}
	}

	if (buildableSpots.empty())
	{
		sf::Text message(font, "You do not own any buildable properties.", 24);

		message.setPosition({ 350.f, 540.f });
		window.draw(message);
		return;
	}

	buildSelection %= static_cast<int>(buildableSpots.size());

	const int selectedSpot = buildableSpots.at(buildSelection);

	propertyData& selectedProperty = game.group->spaces->getPropertyData(selectedSpot);

	std::ostringstream propertyText;
	propertyText << selectedProperty.name << "  Houses: " << selectedProperty.timesBuilt << "/5  Cost: $" << selectedProperty.buildCost;

	sf::Text menuText(font, propertyText.str(), 24);

	menuText.setPosition({ 350.f, 540.f });
	window.draw(menuText);

	if (pressedbutton(buildSelectionButton))
	{
		buildSelection++;
		buildSelection %= static_cast<int>(buildableSpots.size());
	}

	if (pressedbutton(buildbutton))
	{
		game.group->buildHouse(selectedSpot);
	}
}

void GUI::jail() 
{
	//tracks jail time

		//if jailtime equals 1, make a unavoidable popup that says pay jail and it takes the required money away
	if (game.group->players.at(player).inJail == 1)
	{
		sf::Text payjail(font, "Last jail turn: you must pay $50", 32);

		payjail.setPosition({ 420.f, 480.f });

		window.draw(payjail);
	}

	//if jailtime is greater than 1, make popup on screen that says pay jail, paying jail sets time to zero
	if (game.group->players.at(player).inJail > 0 && pressedbutton(jailbutton))
	{
		game.group->players.at(player).money -= 50;

		game.group->players.at(player).inJail = -1; //-1 means not in jail in Group
	}
}

void GUI::pause() //pause button on top of screen
{
	//text at top middle that takes you back to original window to play or quit
	if (pressedbutton(menubutton))
	{
		gotomenu = true;
	}
}

void GUI::stockmenu()
{
	bool buying = true;
	const std::string tickers[4] = { "TECH", "OIL", "BIO", "RETAIL" };
	const std::string& ticker = tickers[stockindex];

	Player& p = game.group->players.at(player);

	auto stocks = p.playerPortfolio.getAvailableStocks();
	auto stock = stocks.find(ticker);

	// Prevent .at(ticker) from crashing if the stock was not initialized.
	if (stock == stocks.end())
	{
		return;
	}

	int price = stock->second.currentPrice;

	std::ostringstream stockStr;
	stockStr << ticker
		<< "  $" << price
		<< "   You own: "
		<< p.playerPortfolio.getShareCount(ticker);

	sf::Text stockText(font, stockStr.str(), 32);
	stockText.setPosition({ 420.f, 380.f });
	window.draw(stockText);

	if (pressedbutton(nextbutton))
	{
		stockindex = (stockindex + 1) % 4;
	}

	if (pressedbutton(buystockbutton)&&buying)
	{
		p.playerPortfolio.buyShares(ticker, 1, p.money);
		buying = false;
	}

	if (pressedbutton(sellstockbutton))
	{
		p.playerPortfolio.sellShares(ticker, 1, p.money);
	}
}

void GUI::auction() //bid, increase bid, pullout bid
{

}

bool GUI::pressedbutton(Button& button)
{
	button.update(this->window);
	button.render(this->window);

	if (button.ispressed())
	{
		return true;
	}

	return false;
}