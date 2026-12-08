//Priscilla Gomez

//prompted ai to debug code using error list and in developing framework for a button locations function

#include "GUI.h"

GUI::GUI(Game& game, sf::RenderWindow& window, const sf::Font& font, Button& menuButton)
	: game(game),
	window(window),
	font(font),
	menubutton(menuButton),
	rollbutton(font, "Roll", 32, { 300.f, 700.f }),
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
		buy();

		stockmenu();

		if (pressedbutton(endbutton))
		{
			rolled = false;
		}
	}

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
	sf::Color colors[2] = {sf::Color::Red, sf::Color::Blue};

	for (int i = 0; i < game.group->players.size(); i++)
	{
		sf::CircleShape playersprite(12.f);

		playersprite.setFillColor(colors[i % 2]);

		playersprite.setPosition(spots[game.group->players.at(i).space % 40] + sf::Vector2f(i * 10.f - 20.f, 0.f));

		window.draw(playersprite);
	}
}

void GUI::locations() //marks locations for sprites
{
	//board is split into 11 x 11 squares, GO is bottom right
	float w = window.getSize().x / 11.f;
	float h = window.getSize().y / 11.f;

	for (int i = 0; i <= 10; i++)
	{
		spots[i] = { (10 - i) * w, 10 * h };                //bottom row, going left
		spots[(10 + i) % 40] = { 0.f, (10 - i) * h };       //left side, going up
		spots[(20 + i) % 40] = { i * w, 0.f };              //top row, going right
		spots[(30 + i) % 40] = { 10 * w, i * h };           //right side, going down
	}
	for (int i = 0; i < 40; i++)
	{
		spots[i] += { w / 2.f - 12.f, h / 2.f - 12.f };     //center of the square
	}
}

void GUI::house() //sprites
{
	//make house sprites to be placed 
	for (int i = 0; i < 40; i++)
	{
		for (int j = 0; j < houses[i]; j++)
		{
			sf::RectangleShape houseSprite({ 10.f, 10.f });

			if (houses[i] == 5) //5 = hotel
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

void GUI::buy() //buy house function
{
	//popup option in turn
	if (!pressedbutton(buildbutton))
	{	
		return;
	}


	int spot = game.group->players.at(player).space % 40;

	propertyData property = game.group->spaces->getPropertyData(spot);


	//if chosen then money is reduced
	if (property.type == 5 && houses[spot] < 5 && game.group->players.at(player).money >= property.buildCost)
	{
		game.group->players.at(player).money -= property.buildCost;

		//house sprite placed on board png
		houses[spot]++;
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

void GUI::stockmenu() //for stocks: menus for 4 tickers and how much they'd want to sell/ buy
{
	std::string tickers[4] = { "Tech", "Oil", "Bio", "Retail" };

	std::string ticker = tickers[stockindex];


	Player& p = game.group->players.at(player);

	int price = p.playerPortfolio.getAvailableStocks().at(ticker).currentPrice;


	std::ostringstream stockStr;
	stockStr << ticker << "  $" << price << "   You own: " << p.playerPortfolio.getShareCount(ticker);

	sf::Text stockText(font, stockStr.str(), 32);

	stockText.setPosition({ 420.f, 380.f });

	window.draw(stockText);


	if (pressedbutton(nextbutton))
	{
		stockindex = (stockindex + 1) % 4;
	}
	if (pressedbutton(buystockbutton))
	{
		p.playerPortfolio.buyShares(ticker, 1, p.money);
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