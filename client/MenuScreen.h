#pragma once
#include "../gui/Button.h"

#include <SFML/Graphics.hpp>
#include <string>

// the first screen. it only collects what is needed to create or join a room
// and leaves the connecting to main
class MenuScreen {
public:
  enum Choice { NONE, CREATE, JOIN, DEBUG };

  MenuScreen(sf::RenderWindow &newWindow, const sf::Font &newFont);

  void handleEvent(const sf::Event &event);
  Choice draw();
  void setStatus(const std::string &newStatus);

  std::string getName() const;
  std::string getHost() const;
  std::string getCode() const;

private:
  enum Field { NAME, HOST, CODE };

  void drawCard();
  void drawField(Field field, const std::string &label, float y);
  void drawCentered(const std::string &text, float y, unsigned int size,
                    sf::Color color);
  std::string &textOf(Field field);
  bool clicked(Button &button);

  sf::RenderWindow &window;
  const sf::Font &font;
  Button createButton;
  Button joinButton;
  Button connectButton;
  Button backButton;
  Button debugButton;

  bool joining;
  Field active;
  bool mouseWasDown;
  std::string name;
  std::string host;
  std::string code;
  std::string status;
};
