//Priscilla Gomez & Aaron

//used this as reference https://www.youtube.com/watch?v=uGh6LR2VtLc

#include "game.h"
#include <iostream>
#include <vector>
#include <SFML/Graphics.hpp>
#include "Button.h"
#include "GUI.h"

int main(int argc, char** argv)
{
    sf::RenderWindow window(sf::VideoMode({ 1200, 900 }), "Stockopoly");

    std::vector<Button*> buttonVec;
    bool inGame = false;   // false = menu screen, true = game screen

    // Game background
    sf::Texture bgTexture;
    if (!bgTexture.loadFromFile("StockopolyBG.png"))
    {
        std::cout << "Could not load StockopolyBG.png\n";
        return 42;
    }

    sf::Sprite background(bgTexture);

    // Stretch the image to fill the whole window
    background.setScale({ window.getSize().x / static_cast<float>(bgTexture.getSize().x),
                          window.getSize().y / static_cast<float>(bgTexture.getSize().y) });


    sf::RectangleShape rectangle(sf::Vector2f(120, 50));

    rectangle.setSize(sf::Vector2f(100, 100));

    rectangle.setFillColor(sf::Color(153, 51, 0));

    rectangle.setScale({ 9.f, 7.f });
    rectangle.scale({ 0.9f, 0.325f });
    rectangle.setPosition({ 190.f, 180.f });

    rectangle.setOutlineThickness(4.f);
    rectangle.setOutlineColor(sf::Color(0, 0, 0));


    sf::Font font;

    if (!font.openFromFile("IMPACT.TTF"))
    {
        std::cout << "Could not load IMPACT.TTF\n";
        return 42;
    }

    sf::Text text(font, "Stockopoly", 125);

    text.setFillColor(sf::Color::White);

    sf::FloatRect bounds(text.getLocalBounds());

    text.setOrigin({ bounds.position.x + bounds.size.x / 2.f,
                     bounds.position.y + bounds.size.y / 2.f });

    text.setPosition({ window.getSize().x / 2.f, window.getSize().y / 3.f });


    // Play and Quit are buttons (index 0 = Play, index 1 = Quit)
    buttonVec.push_back(new Button(font, "Play", 85,
        { window.getSize().x / 2.f, window.getSize().y / 1.50f }));
    buttonVec.push_back(new Button(font, "Quit", 75,
        { window.getSize().x / 2.f, window.getSize().y / 1.20f }));

    // Game screen button: takes you back to the menu
    Button menuButton(font, "Menu", 40, { 600.f, 30.f });

    Game game;
    game.gui = new GUI(game, window, font, menuButton);


    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

            // Esc also goes back to the menu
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
        else
        {
            menuButton.update(window);

            if (menuButton.ispressed())         // Menu
            {
                inGame = false;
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
            window.draw(background);    // drawn first, so it sits behind everything
            menuButton.render(window);  // drawn on top of the backgroun
            inGame = game.gui->turn();
        }

        window.display();
    }

    for (size_t i = 0; i < buttonVec.size(); i++)
    {
        delete buttonVec[i];
    }
}

int Game::gameLoop()
{
    sf::RenderWindow window(sf::VideoMode({ 1200, 900 }), "Stockopoly");
    sf::Font font;

    if (!font.openFromFile("IMPACT.TTF"))
    {
        std::cout << "Could not load IMPACT.TTF\n";
        return 42;
    }

    while (this->getWinner() == -1) {
        //Pre-turn state saving:
        int preMoney = this->group->players.at(this->group->currentPlayer).money;
        int preSpace = this->group->players.at(this->group->currentPlayer).space;
        int preJail = this->group->players.at(this->group->currentPlayer).inJail;
        this->takeTurn();
        if (this->group->purchasePending == true) {
            sf::Text prompt(font, "Buy property for $" + std::to_string(this->group->pendingProperty.cost) + "?", 28);

            prompt.setPosition({ 350.f, 600.f });
            window.draw(prompt);

            if (this->gui->pressedbutton(this->gui->buypropertybutton))
            {
                this->group->buyProperty(this->group->pendingProperty, true);

                this->group->purchasePending = false;
            }
            else if (this->gui->pressedbutton(this->gui->notbuypropertybutton))
            {
                this->group->purchasePending = false;
                this->gui->auction();
            }
        }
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
