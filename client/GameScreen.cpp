#include "GameScreen.h"

#include <sstream>

const int SQUARE_COUNT = 40;
const float GRID = 11.f;
const sf::Color PLAYER_COLORS[4] = {sf::Color::Red, sf::Color::Blue,
                                    sf::Color(0, 140, 0),
                                    sf::Color(200, 120, 0)};

GameScreen::GameScreen(sf::RenderWindow &newWindow, const sf::Font &newFont,
                       ClientSession &newSession, const std::string &newCode,
                       const std::string &newName)
    : window(newWindow), font(newFont), session(newSession), code(newCode),
      name(newName), startButton(newFont, "Start", 48, {600.f, 600.f}),
      rollButton(newFont, "Roll", 32, {300.f, 700.f}),
      buyButton(newFont, "Buy", 32, {420.f, 700.f}),
      declineButton(newFont, "Decline", 32, {560.f, 700.f}),
      endButton(newFont, "End Turn", 32, {720.f, 700.f}),
      jailButton(newFont, "Pay Jail", 32, {880.f, 700.f}),
      nextButton(newFont, "Next", 28, {420.f, 560.f}),
      buyStockButton(newFont, "Buy Stock", 28, {560.f, 560.f}),
      sellStockButton(newFont, "Sell Stock", 28, {740.f, 560.f}),
      started(false), mouseWasDown(false), stockIndex(0),
      status("Connecting...") {}

void GameScreen::update() {
  std::vector<ClientEvent> events;
  session.poll(events);
  for (const ClientEvent &event : events) {
    handleEvent(event);
  }
}

void GameScreen::handleEvent(const ClientEvent &event) {
  if (event.kind == ClientEvent::WELCOME) {
    session.join(code, name, 0);
    status = "Joining room " + code;
  } else if (event.kind == ClientEvent::ROOM_JOINED) {
    status = "Joined as player " + std::to_string(session.getSeat() + 1);
  } else if (event.kind == ClientEvent::LOBBY) {
    lobby = event.data;
  } else if (event.kind == ClientEvent::STATE) {
    view = event.view;
    started = true;
    status.clear();
  } else if (event.kind == ClientEvent::REJECTED) {
    status = "Refused: " + getString(event.data, "reason");
  } else if (event.kind == ClientEvent::ERROR) {
    status = "Error: " + getString(event.data, "message");
  } else if (event.kind == ClientEvent::DISCONNECTED) {
    status = "Disconnected from server";
  }
}

void GameScreen::draw() {
  if (started) {
    drawBoard();
    drawTokens();
    drawInfo();
    drawStockMenu();
    drawGameButtons();
  } else {
    drawLobby();
  }
  drawText(status, 200.f, 770.f, 28);
  mouseWasDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
}

void GameScreen::drawLobby() {
  drawText("Room " + code, 480.f, 200.f, 64);
  if (!lobby.is_object() || !lobby.contains("players")) {
    return;
  }
  float y = 320.f;
  for (const Json &player : lobby["players"]) {
    std::string line = "Player " + std::to_string(getInt(player, "seat") + 1) +
                       "  " + getString(player, "name");
    if (getInt(player, "seat") == getInt(lobby, "hostSeat")) {
      line += "  (host)";
    }
    drawText(line, 460.f, y, 36);
    y += 50.f;
  }
  if (session.getSeat() == getInt(lobby, "hostSeat", -1) &&
      clicked(startButton)) {
    session.startGame(0, 0, 10);
  }
}

void GameScreen::drawBoard() {
  float w = window.getView().getSize().x / GRID;
  float h = window.getView().getSize().y / GRID;
  for (int spot = 0; spot < SQUARE_COUNT; spot++) {
    sf::RectangleShape square({w - 4.f, h - 4.f});
    square.setPosition(spotPosition(spot) + sf::Vector2f(2.f, 2.f));
    square.setOutlineThickness(2.f);
    square.setOutlineColor(sf::Color::Black);
    int owner = spot < static_cast<int>(view.squares.size())
                    ? view.squares[spot].ownerSeat
                    : -1;
    if (owner >= 0) {
      sf::Color fill = PLAYER_COLORS[owner % 4];
      fill.a = 110;
      square.setFillColor(fill);
    } else {
      square.setFillColor(sf::Color(240, 240, 220));
    }
    window.draw(square);
    drawText(std::to_string(spot), spotPosition(spot).x + 6.f,
             spotPosition(spot).y + 4.f, 18);
  }
}

void GameScreen::drawTokens() {
  float w = window.getView().getSize().x / GRID;
  float h = window.getView().getSize().y / GRID;
  for (const PlayerView &player : view.players) {
    sf::CircleShape token(12.f);
    token.setFillColor(PLAYER_COLORS[player.seat % 4]);
    token.setOutlineThickness(2.f);
    token.setOutlineColor(sf::Color::Black);
    token.setPosition(
        spotPosition(player.position) +
        sf::Vector2f(w / 2.f - 30.f + player.seat * 14.f, h / 2.f - 6.f));
    window.draw(token);
  }
}

void GameScreen::drawInfo() {
  float y = 130.f;
  for (const PlayerView &player : view.players) {
    std::ostringstream line;
    line << (player.seat == view.currentSeat ? "> " : "  ") << "Player "
         << player.seat + 1 << " " << player.name << "   $" << player.cash
         << "   worth $" << player.netWorth;
    if (player.inJail) {
      line << "   in jail";
    }
    if (player.bankrupt) {
      line << "   bankrupt";
    }
    if (player.seat == session.getSeat()) {
      line << "   (you)";
    }
    drawText(line.str(), 200.f, y, 28);
    y += 40.f;
  }
  if (view.d1 > 0) {
    drawText("Dice: " + std::to_string(view.d1) + " + " +
                 std::to_string(view.d2),
             200.f, 330.f, 32);
  }
  if (view.pending.kind == "BuyDecision") {
    drawText("Square " + std::to_string(view.pending.spaceIndex) +
                 " is for sale at $" + std::to_string(view.pending.amount),
             200.f, 380.f, 32);
  } else if (view.pending.kind == "MarketOpenBurst") {
    drawText("Market open! " + std::to_string(view.pending.ticksRemaining) +
                 " ticks left",
             200.f, 380.f, 32);
  }
  if (view.phase == "GameOver") {
    drawText("Game over", 480.f, 430.f, 56);
  } else if (!isMyTurn() &&
             view.currentSeat < static_cast<int>(view.players.size())) {
    drawText("Waiting for " + view.players[view.currentSeat].name, 200.f, 430.f,
             32);
  }
}

void GameScreen::drawStockMenu() {
  if (view.stocks.empty()) {
    return;
  }
  const StockView &stock = view.stocks[stockIndex % view.stocks.size()];
  int owned = 0;
  int seat = session.getSeat();
  if (seat >= 0 && seat < static_cast<int>(view.players.size())) {
    for (const HoldingView &holding : view.players[seat].holdings) {
      if (holding.symbol == stock.symbol) {
        owned = holding.shares;
      }
    }
  }
  drawText(stock.symbol + "  $" + std::to_string(stock.price) +
               "   You own: " + std::to_string(owned),
           200.f, 490.f, 32);
  if (clicked(nextButton)) {
    stockIndex = (stockIndex + 1) % static_cast<int>(view.stocks.size());
  }
  if (!isMyTurn()) {
    return;
  }
  Json args;
  args["symbol"] = stock.symbol;
  args["quantity"] = 1;
  if (clicked(buyStockButton)) {
    session.sendAction("buyStock", args);
  }
  if (clicked(sellStockButton)) {
    session.sendAction("sellStock", args);
  }
}

void GameScreen::drawGameButtons() {
  if (!isMyTurn() || view.phase == "GameOver") {
    return;
  }
  if (view.pending.kind == "BuyDecision") {
    if (clicked(buyButton)) {
      session.sendAction("buyProperty");
    }
    if (clicked(declineButton)) {
      session.sendAction("declineProperty");
    }
    return;
  }
  if (view.pending.kind != "None") {
    return;
  }
  if (clicked(rollButton)) {
    session.sendAction("rollDice");
  }
  if (clicked(endButton)) {
    session.sendAction("endTurn");
  }
  int seat = session.getSeat();
  if (seat < static_cast<int>(view.players.size()) &&
      view.players[seat].inJail && clicked(jailButton)) {
    session.sendAction("payJailFine");
  }
}

void GameScreen::drawText(const std::string &text, float x, float y,
                          unsigned int size) {
  sf::Text label(font, text, size);
  label.setFillColor(sf::Color::Black);
  label.setPosition({x, y});
  window.draw(label);
}

bool GameScreen::clicked(Button &button) {
  button.update(window);
  button.render(window);
  // Button reports pressed every frame the mouse is held, so only the first
  // frame counts or one click would send the action sixty times
  return button.ispressed() && !mouseWasDown;
}

bool GameScreen::isMyTurn() const {
  return session.getSeat() >= 0 && session.getSeat() == view.currentSeat;
}

sf::Vector2f GameScreen::spotPosition(int spot) const {
  float w = window.getView().getSize().x / GRID;
  float h = window.getView().getSize().y / GRID;
  int side = (spot % SQUARE_COUNT) / 10;
  int step = (spot % SQUARE_COUNT) % 10;
  if (side == 0) {
    return {(10 - step) * w, 10 * h};
  }
  if (side == 1) {
    return {0.f, (10 - step) * h};
  }
  if (side == 2) {
    return {step * w, 0.f};
  }
  return {10 * w, step * h};
}
