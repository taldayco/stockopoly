#pragma once
#include "../gui/Button.h"
#include "../net/ClientSession.h"

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// draws whatever the last snapshot says and turns clicks into actions. no
// rules live here, the server decides everything
class GameScreen {
public:
  GameScreen(sf::RenderWindow &newWindow, const sf::Font &newFont,
             ClientSession &newSession, const std::string &newCode,
             const std::string &newName);

  void update();
  void draw();

private:
  void handleEvent(const ClientEvent &event);
  void drawBoard();
  void drawTokens();
  void drawInfo();
  void drawLobby();
  void drawGameButtons();
  void drawStockMenu();
  void drawText(const std::string &text, float x, float y, unsigned int size);
  bool clicked(Button &button);
  bool isMyTurn() const;
  sf::Vector2f spotPosition(int spot) const;

  sf::RenderWindow &window;
  const sf::Font &font;
  ClientSession &session;
  std::string code;
  std::string name;

  Button startButton;
  Button rollButton;
  Button buyButton;
  Button declineButton;
  Button endButton;
  Button jailButton;
  Button nextButton;
  Button buyStockButton;
  Button sellStockButton;

  GameView view;
  Json lobby;
  bool started;
  bool mouseWasDown;
  int stockIndex;
  std::string status;
};
