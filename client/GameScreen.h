#pragma once
#include "../gui/Button.h"
#include "../net/ClientSession.h"
#include "StockChart.h"

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// draws whatever the last snapshot says and turns clicks into actions. no
// rules live here, the server decides everything
class GameScreen {
public:
  GameScreen(sf::RenderWindow &newWindow, const sf::Font &newFont,
             ClientSession &newSession, const std::string &newCode,
             const std::string &newName, bool newDebug = false);

  void update();
  void draw();
  bool isLeaving() const;

private:
  enum Screen { BOARD, MENU, MARKET, PROPERTIES, TRADE };

  void handleEvent(const ClientEvent &event);
  void locations();
  void drawBoard();
  void drawTokens();
  void drawInfo();
  void drawPlayerPanel(const PlayerView &player);
  void drawLobby();
  void drawGameButtons();
  void drawMenu();
  void drawOverlay(const std::string &title);
  void drawMarket();
  void drawProperties();
  void drawWinner();
  void drawAuction();
  void drawTradeMenu();
  void drawTradeOffer();
  void drawPanel(sf::FloatRect area, sf::Color fill);
  void drawBoardPanel(float y, float height);
  void send(const std::string &action, const Json &args = Json::object());
  int actingPlayer() const;
  void drawText(const std::string &text, float x, float y, unsigned int size,
                sf::Color color = sf::Color::Black);
  bool clickedArea(sf::FloatRect area);
  int sharesOwned(const std::string &symbol) const;
  bool clicked(Button &button);
  bool isMyTurn() const;
  std::string playerName(int seat) const;
  std::string spotName(int spot) const;
  int nextOwned(int seat, int after) const;
  int nextTradePartner(int after) const;

  sf::RenderWindow &window;
  const sf::Font &font;
  ClientSession &session;
  std::string code;
  std::string name;

  Button startButton;
  Button leaveButton;
  Button rollButton;
  Button buyButton;
  Button declineButton;
  Button endButton;
  Button jailButton;
  Button menuButton;
  Button marketButton;
  Button propertiesButton;
  Button tradeButton;
  Button backButton;
  Button closeButton;
  Button menuCloseButton;
  Button buyStockButton;
  Button sellStockButton;
  Button bidButton;
  Button pullOutButton;
  Button partnerButton;
  Button wantButton;
  Button cashUpButton;
  Button cashDownButton;
  Button offerButton;
  Button cancelButton;
  Button acceptButton;
  Button rejectButton;
  Button mortgageButton;
  Button unmortgageButton;
  Button buildButton;
  Button sellHouseButton;

  StockChart chart;
  bool debug;
  bool debugStarted;
  sf::Texture boardTexture;
  bool hasBoardTexture;
  sf::Vector2f spots[40];

  GameView view;
  Json lobby;
  bool started;
  bool leaving;
  bool mouseWasDown;
  int stockIndex;
  int propertyIndex;
  Screen screen;
  int tradePartner;
  int tradeWant;
  int tradeCash;
  std::string status;
};
