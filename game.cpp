#include "game.h"
#include <SFML/Graphics.hpp>
#include "Button.h"

void Game::playGame() {
    sf::RenderWindow window(sf::VideoMode({ 800, 600 }), "Stockopoly");

    std::vector<Button*> buttonVec;
    bool inGame = false;   // placeholder: Play switches to this

    /*  sf::Texture texture;
      if (!texture.loadFromFile("logo.png"))
      {
          return 42;
      }

      sf::Sprite title(texture);
      title.setPosition({ 1,1 });*/


    sf::RectangleShape rectangle(sf::Vector2f(120, 50));

    rectangle.setSize(sf::Vector2f(100, 100));

    rectangle.setFillColor(sf::Color(153, 51, 0));

    rectangle.setScale({ 9.f, 3.f });
    rectangle.scale({ 0.7f, 0.7f });
    rectangle.setPosition({ 80.f, 95.f });

    rectangle.setOutlineThickness(4.f);
    rectangle.setOutlineColor(sf::Color(0, 0, 0));


    sf::Font font;

    if (!font.openFromFile("IMPACT.TTF"))
    {
        std::cout << "Could not load IMPACT.TTF\n";
        return;
    }

    sf::Text text(font, "Stockopoly", 105);

    text.setFillColor(sf::Color::White);

    sf::FloatRect bounds(text.getLocalBounds());

    text.setOrigin({ bounds.position.x + bounds.size.x / 2.f,
                     bounds.position.y + bounds.size.y / 2.f });

    text.setPosition({ window.getSize().x / 2.f, window.getSize().y / 3.f });


    // Play and Quit are now buttons (index 0 = Play, index 1 = Quit)
    buttonVec.push_back(new Button(font, "Play", 65,
        { window.getSize().x / 2.f, window.getSize().y / 1.50f }));
    buttonVec.push_back(new Button(font, "Quit", 55,
        { window.getSize().x / 2.f, window.getSize().y / 1.20f }));


    sf::Text gametext(font, "Game here", 36);
    gametext.setFillColor(sf::Color::Black);
    gametext.setPosition({ 40.f, 40.f });


    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::Escape)
                    inGame = false;
            }
        }

        if (!inGame)
        {
            for (size_t i = 0; i < buttonVec.size(); i++)
            {
                buttonVec[i]->update(window);
            }

            if (buttonVec[0]->ispressed())      // Play
            {
                inGame = true;
            }
            else if (buttonVec[1]->ispressed()) // Quit
            {
                window.close();
            }
        }

        window.clear(sf::Color(204, 255, 204));

        if (!inGame)
        {
            window.draw(rectangle);
            window.draw(text);

            for (size_t i = 0; i < buttonVec.size(); i++)
            {
                buttonVec[i]->render(window);
            }
        }
        else
        {
            window.draw(gametext);
        }

        //window.draw(title);
        window.display();
    }

    for (size_t i = 0; i < buttonVec.size(); i++)
    {
        delete buttonVec[i];
    }
}

int Game::gameLoop() {
    while (this->getWinner() == -1) {
        //Pre-turn state saving:
		int preMoney = this->group->players.at(this->group->currentPlayer).money;
		int preSpace = this->group->players.at(this->group->currentPlayer).space;
		int preJail = this->group->players.at(this->group->currentPlayer).inJail;
        this->takeTurn();
        //Post-turn state saving:
        int postMoney = this->group->players.at(this->group->currentPlayer).money;
        int postSpace = this->group->players.at(this->group->currentPlayer).space;
        int postJail = this->group->players.at(this->group->currentPlayer).inJail;
        //This is where menus and sprite updating would go

    }
    return this->getWinner();
}

void Game::takeTurn() {
	int r1 = Money::getRandom(1, 6);
	int r2 = Money::getRandom(1, 6);
	this->group->takeTurn(r1, r2);
}

int Game::getWinner() {
	return this->group->isGameOver();
}