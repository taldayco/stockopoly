//Priscilla Gomez

#pragma once

#include <SFML/System.hpp>
#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>

enum button_states { IDLE = 0, HOVER, PRESSED };

class Button
{
private:
	sf::Text shape;
	sf::Color coloridle;
	sf::Color colorhover;
	sf::Color colorpressed;
	int buttonstate;
	bool wasMouseDown = false;
public:
	Button(const sf::Font& font, const std::string& label, unsigned int size, sf::Vector2f position);
	~Button();

	bool ispressed() const;
	bool ishover() const;

	void update(const sf::RenderWindow& window);
	void render(sf::RenderTarget& target);
};