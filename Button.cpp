//Priscilla Gomez

//used this as reference https://www.youtube.com/watch?v=CaXJjoMwPxA&list=PL6xSOsbVA1ea7eMFwjkEKq_Ua9icq1EaT&index=4

#include "Button.h"

Button::Button(const sf::Font& font, const std::string& label, unsigned int size, sf::Vector2f position) 
	: shape(font, label, size)
{
	this->coloridle = sf::Color(153, 51, 0);
	this->colorhover = sf::Color(255, 140, 0);
	this->colorpressed = sf::Color::Red;

	this->buttonstate = IDLE;
	this->shape.setFillColor(this->coloridle);

	// Center the text on the position (same as your original text code)
	sf::FloatRect bounds(this->shape.getLocalBounds());

	this->shape.setOrigin({ bounds.position.x + bounds.size.x / 2.f,
								bounds.position.y + bounds.size.y / 2.f });

	this->shape.setPosition(position);
}

Button::~Button()
{}

bool Button::ispressed() const
{
	return this->buttonstate == PRESSED;
}

bool Button::ishover() const
{
	return this->buttonstate == HOVER;
}

void Button::update(const sf::RenderWindow& window)
{
	sf::Vector2f mousePosView = window.mapPixelToCoords(sf::Mouse::getPosition(window));

	bool mouseDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);

	if (this->shape.getGlobalBounds().contains(mousePosView))
	{
		this->shape.setFillColor(this->colorhover);
		this->buttonstate = HOVER;

		if ((sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) && (!this->wasMouseDown))
		{
			this->shape.setFillColor(this->colorpressed);
			this->buttonstate = PRESSED;
		}
	}
	else
	{
		this->shape.setFillColor(this->coloridle);
		this->buttonstate = IDLE;
	}
	this->wasMouseDown = mouseDown;
}

void Button::render(sf::RenderTarget& target)
{
	target.draw(this->shape);
}