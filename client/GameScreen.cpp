#include "GameScreen.h"

const int SQUARE_COUNT = 40;
const int TRADE_CASH_STEP = 50;
const float TEXT_X = 320.f;
const float BUTTON_Y = 738.f;
const int PROPERTY_ROWS = 14;
const float OVERLAY_X = 216.f;
const int BID_STEP = 10;
const sf::Color PANEL_COLOR(255, 250, 235);
const sf::Color ROW_COLOR(245, 238, 220);
const sf::Color SELECTED_COLOR(215, 232, 205);
const sf::Color BOARD_PANEL_COLOR(255, 255, 255, 225);
const sf::Color OUTLINE_COLOR(153, 51, 0);
const sf::Color HEADING_COLOR(190, 30, 60);
const sf::Color PLAYER_COLORS[4] = {sf::Color::Red, sf::Color::Blue,
                                    sf::Color(0, 140, 0),
                                    sf::Color(200, 120, 0)};

GameScreen::GameScreen(sf::RenderWindow &newWindow, const sf::Font &newFont,
                       ClientSession &newSession, const std::string &newCode,
                       const std::string &newName, bool newDebug)
    : window(newWindow), font(newFont), session(newSession), code(newCode),
      name(newName), startButton(newFont, "Start", 48, {600.f, 600.f}),
      leaveButton(newFont, "Back", 44, {600.f, 720.f}),
      rollButton(newFont, "Roll", 32, {350.f, BUTTON_Y}),
      buyButton(newFont, "Buy Property", 32, {430.f, BUTTON_Y}),
      declineButton(newFont, "Don't Buy", 32, {650.f, BUTTON_Y}),
      endButton(newFont, "End Turn", 32, {480.f, BUTTON_Y}),
      jailButton(newFont, "Pay Jail", 32, {640.f, BUTTON_Y}),
      menuButton(newFont, "Menu", 32, {820.f, BUTTON_Y}),
      marketButton(newFont, "Market", 36, {600.f, 390.f}),
      propertiesButton(newFont, "Properties", 36, {600.f, 450.f}),
      tradeButton(newFont, "Trade", 36, {600.f, 510.f}),
      backButton(newFont, "Back", 28, {870.f, 108.f}),
      closeButton(newFont, "Close", 28, {950.f, 108.f}),
      menuCloseButton(newFont, "Close", 28, {600.f, 580.f}),
      buyStockButton(newFont, "Buy", 34, {760.f, 745.f}),
      sellStockButton(newFont, "Sell", 34, {880.f, 745.f}),
      bidButton(newFont, "Bid", 32, {430.f, BUTTON_Y}),
      pullOutButton(newFont, "Pull Out", 32, {610.f, BUTTON_Y}),
      partnerButton(newFont, "Change", 26, {800.f, 246.f}),
      wantButton(newFont, "Change", 26, {800.f, 316.f}),
      cashUpButton(newFont, "+ $50", 26, {860.f, 386.f}),
      cashDownButton(newFont, "- $50", 26, {760.f, 386.f}),
      offerButton(newFont, "Send Offer", 36, {600.f, 500.f}),
      cancelButton(newFont, "Cancel", 32, {610.f, BUTTON_Y}),
      acceptButton(newFont, "Accept", 32, {430.f, BUTTON_Y}),
      rejectButton(newFont, "Reject", 32, {610.f, BUTTON_Y}),
      mortgageButton(newFont, "Mortgage", 30, {300.f, 800.f}),
      unmortgageButton(newFont, "Unmortgage", 30, {300.f, 800.f}),
      buildButton(newFont, "Build House", 30, {560.f, 800.f}),
      sellHouseButton(newFont, "Sell House", 30, {820.f, 800.f}),
      chart(newWindow, newFont), debug(newDebug), debugStarted(false),
      hasBoardTexture(false), started(false), leaving(false),
      mouseWasDown(false), stockIndex(0), propertyIndex(-1), screen(BOARD),
      tradePartner(-1), tradeWant(-1), tradeCash(0), status("Connecting...") {
  hasBoardTexture = boardTexture.loadFromFile("StockopolyBG.png");
  locations();
}

// square centers Aaron measured against the board image, in the fixed 1200 by
// 900 view
void GameScreen::locations() {
  const float left[11] = {830.f, 745.f, 681.f, 617.f, 553.f, 489.f,
                          425.f, 361.f, 297.f, 233.f, 110.f};
  const float top[11] = {230.f, 330.f, 400.f, 470.f, 530.f, 602.f,
                         674.f, 736.f, 800.f, 863.f, 960.f};
  const float right[11] = {110.f, 220.f, 282.f, 344.f, 406.f, 485.f,
                           554.f, 622.f, 690.f, 750.f, 850.f};
  const float bottom[10] = {960.f, 865.f, 800.f, 733.f, 670.f,
                            600.f, 530.f, 470.f, 400.f, 335.f};
  for (int i = 0; i <= 10; i++) {
    spots[i] = {230.f, left[i]};
    spots[10 + i] = {top[i], 110.f};
    spots[20 + i] = {960.f, right[i]};
  }
  for (int i = 1; i < 10; i++) {
    spots[30 + i] = {bottom[i], 850.f};
  }
}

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
    status = "Joined as player " + std::to_string(session.getPlayer() + 1);
  } else if (event.kind == ClientEvent::LOBBY) {
    lobby = event.data;
    // debug adds a second local player and starts at once so the board opens
    // with no lobby
    if (debug && !debugStarted) {
      debugStarted = true;
      Json second;
      second["name"] = "Player 2";
      session.startGame(0, 0, 10, 0, Json::array({second}));
    }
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
    bool interrupted =
        view.pending.kind == "Auction" || view.pending.kind == "Trade";
    // an auction or a trade offer needs an answer, so it closes any open menu
    if (interrupted || view.winnerSeat != -1) {
      screen = BOARD;
    }
    if (view.winnerSeat != -1) {
      drawWinner();
    } else if (screen == MENU) {
      drawMenu();
    } else if (screen == MARKET) {
      drawMarket();
    } else if (screen == PROPERTIES) {
      drawProperties();
    } else if (screen == TRADE) {
      drawTradeMenu();
    } else if (view.pending.kind == "Auction") {
      drawAuction();
    } else if (view.pending.kind == "Trade") {
      drawTradeOffer();
    } else {
      drawGameButtons();
    }
    if (screen == BOARD && view.winnerSeat == -1) {
      drawText(status, 470.f, 692.f, 20);
    }
  } else {
    drawLobby();
    drawText(status, TEXT_X, 780.f, 24);
  }
  mouseWasDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
}

bool GameScreen::isLeaving() const { return leaving; }

void GameScreen::drawLobby() {
  drawText("Room " + code, 480.f, 200.f, 64);
  if (clicked(leaveButton)) {
    session.leave();
    leaving = true;
  }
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
  if (session.getPlayer() == getInt(lobby, "hostSeat", -1) &&
      clicked(startButton)) {
    session.startGame(0, 0, 10);
  }
}

void GameScreen::drawBoard() {
  if (hasBoardTexture) {
    sf::Sprite background(boardTexture);
    background.setScale({window.getView().getSize().x /
                             static_cast<float>(boardTexture.getSize().x),
                         window.getView().getSize().y /
                             static_cast<float>(boardTexture.getSize().y)});
    window.draw(background);
  }
  for (int spot = 0; spot < SQUARE_COUNT; spot++) {
    if (!hasBoardTexture) {
      sf::RectangleShape square({56.f, 56.f});
      square.setOrigin({28.f, 28.f});
      square.setPosition(spots[spot]);
      square.setFillColor(sf::Color(240, 240, 220));
      square.setOutlineThickness(2.f);
      square.setOutlineColor(sf::Color::Black);
      window.draw(square);
      drawText(std::to_string(spot), spots[spot].x - 24.f, spots[spot].y - 26.f,
               16);
    }
    int owner = spot < static_cast<int>(view.squares.size())
                    ? view.squares[spot].ownerSeat
                    : -1;
    if (owner < 0) {
      continue;
    }
    const SquareView &square = view.squares[spot];
    sf::RectangleShape marker({40.f, 8.f});
    marker.setOrigin({20.f, 4.f});
    marker.setPosition(spots[spot] + sf::Vector2f(0.f, 24.f));
    marker.setFillColor(square.mortgaged ? sf::Color::White
                                         : PLAYER_COLORS[owner % 4]);
    marker.setOutlineThickness(2.f);
    marker.setOutlineColor(PLAYER_COLORS[owner % 4]);
    window.draw(marker);
    for (int house = 0; house < square.houses; house++) {
      sf::RectangleShape houseSprite({10.f, 10.f});
      houseSprite.setFillColor(square.houses == 5 ? sf::Color::Red
                                                  : sf::Color::Green);
      houseSprite.setOutlineThickness(1.f);
      houseSprite.setOutlineColor(sf::Color::Black);
      houseSprite.setPosition(spots[spot] +
                              sf::Vector2f(house * 12.f - 28.f, -26.f));
      window.draw(houseSprite);
    }
  }
}

void GameScreen::drawTokens() {
  for (const PlayerView &player : view.players) {
    sf::CircleShape token(12.f);
    token.setOrigin({12.f, 12.f});
    token.setFillColor(PLAYER_COLORS[player.seat % 4]);
    token.setOutlineThickness(2.f);
    token.setOutlineColor(sf::Color::Black);
    token.setPosition(spots[player.position % SQUARE_COUNT] +
                      sf::Vector2f(player.seat * 10.f - 15.f, 0.f));
    window.draw(token);
  }
}

void GameScreen::drawInfo() {
  for (const PlayerView &player : view.players) {
    drawPlayerPanel(player);
  }
}

void GameScreen::drawPlayerPanel(const PlayerView &player) {
  float x = player.seat % 2 == 0 ? 12.f : 1022.f;
  float y = player.seat < 2 ? 0.f : 440.f;
  float bottom = view.players.size() > 2 ? y + 420.f : 870.f;
  // the board image only has headings for players 1 and 2
  if (player.seat >= 2 || !hasBoardTexture) {
    sf::Text heading(font, "PLAYER " + std::to_string(player.seat + 1), 26);
    heading.setFillColor(HEADING_COLOR);
    heading.setPosition({x, y + 10.f});
    window.draw(heading);
  }

  sf::CircleShape token(8.f);
  token.setFillColor(PLAYER_COLORS[player.seat % 4]);
  token.setOutlineThickness(2.f);
  token.setOutlineColor(sf::Color::Black);
  token.setPosition({x, y + 58.f});
  window.draw(token);
  std::string label = player.name.substr(0, 12);
  if (player.seat == session.getPlayer() && !debug) {
    label += " (you)";
  }
  drawText(label, x + 24.f, y + 54.f, 20);
  if (player.seat == view.currentSeat) {
    drawText("TURN", x, y + 82.f, 18);
  }

  drawText("$" + std::to_string(player.cash), x, y + 160.f, 30);
  drawText("worth $" + std::to_string(player.netWorth), x, y + 198.f, 18);
  if (player.bankrupt) {
    drawText("bankrupt", x, y + 220.f, 18);
  } else if (player.inJail) {
    drawText("in jail", x, y + 220.f, 18);
  }

  float line = y + 310.f;
  for (const HoldingView &holding : player.holdings) {
    if (holding.shares > 0 && line < bottom) {
      drawText(holding.symbol + " x" + std::to_string(holding.shares), x, line,
               16);
      line += 19.f;
    }
  }
  for (int spot = 0; spot < static_cast<int>(view.squares.size()); spot++) {
    if (view.squares[spot].ownerSeat == player.seat && line < bottom) {
      drawText(spotName(spot) + (view.squares[spot].mortgaged ? " (M)" : ""), x,
               line, 16);
      line += 19.f;
    }
  }
}

void GameScreen::drawMenu() {
  drawPanel(sf::FloatRect({420.f, 290.f}, {360.f, 330.f}), PANEL_COLOR);
  drawText("Menu", 560.f, 300.f, 40);
  if (clicked(marketButton)) {
    screen = MARKET;
  }
  if (clicked(propertiesButton)) {
    screen = PROPERTIES;
  }
  if (clicked(tradeButton)) {
    screen = TRADE;
    tradePartner = -1;
    tradeWant = -1;
    tradeCash = 0;
  }
  if (clicked(menuCloseButton)) {
    screen = BOARD;
  }
}

void GameScreen::drawOverlay(const std::string &title) {
  drawPanel(sf::FloatRect({196.f, 76.f}, {808.f, 798.f}), PANEL_COLOR);
  drawText(title, OVERLAY_X, 86.f, 36);
  int seat = actingPlayer();
  if (seat >= 0 && seat < static_cast<int>(view.players.size())) {
    drawText(view.players[seat].name + "   Cash $" +
                 std::to_string(view.players[seat].cash),
             520.f, 96.f, 22);
  }
  drawText(status, OVERLAY_X, 838.f, 20);
  if (clicked(backButton)) {
    screen = MENU;
  }
  if (clicked(closeButton)) {
    screen = BOARD;
  }
}

static int percentChange(int from, int to) {
  return from == 0 ? 0 : (to - from) * 100 / from;
}

static std::string percentText(int percent) {
  return (percent >= 0 ? "+" : "") + std::to_string(percent) + "%";
}

void GameScreen::drawMarket() {
  drawOverlay("Market");
  if (view.stocks.empty()) {
    return;
  }
  stockIndex = stockIndex % static_cast<int>(view.stocks.size());
  const StockView &selected = view.stocks[stockIndex];
  int total = selected.history.size() < 2
                  ? 0
                  : percentChange(selected.history.front(), selected.price);

  drawText(selected.symbol, OVERLAY_X, 138.f, 30);
  drawText("$" + std::to_string(selected.price), OVERLAY_X, 174.f, 32);
  drawText("ALL-TIME " + percentText(total), 820.f, 150.f, 22,
           total >= 0 ? UP_COLOR : DOWN_COLOR);
  chart.draw(selected.history,
             sf::FloatRect({OVERLAY_X, 222.f}, {768.f, 210.f}));

  drawText("Symbol", 232.f, 448.f, 22);
  drawText("Trend", 400.f, 448.f, 22);
  drawText("Price", 580.f, 448.f, 22);
  drawText("Change", 680.f, 448.f, 22);
  drawText("Shares", 790.f, 448.f, 22);
  drawText("Value", 890.f, 448.f, 22);
  for (int i = 0; i < static_cast<int>(view.stocks.size()); i++) {
    const StockView &stock = view.stocks[i];
    sf::FloatRect row({OVERLAY_X, 482.f + i * 52.f}, {768.f, 46.f});
    if (clickedArea(row)) {
      stockIndex = i;
    }
    sf::RectangleShape line(row.size);
    line.setPosition(row.position);
    line.setFillColor(i == stockIndex ? SELECTED_COLOR : ROW_COLOR);
    window.draw(line);

    int count = static_cast<int>(stock.history.size());
    int change = count < 2 ? 0
                           : percentChange(stock.history[count - 2],
                                           stock.history[count - 1]);
    int shares = sharesOwned(stock.symbol);
    float y = row.position.y + 9.f;
    drawText(stock.symbol, 232.f, y, 22);
    chart.drawTrend(stock.history, sf::FloatRect({390.f, row.position.y + 4.f},
                                                 {150.f, 40.f}));
    drawText("$" + std::to_string(stock.price), 580.f, y, 22);
    drawText(percentText(change), 680.f, y, 22,
             change >= 0 ? UP_COLOR : DOWN_COLOR);
    drawText(std::to_string(shares), 790.f, y, 22);
    drawText("$" + std::to_string(shares * stock.price), 890.f, y, 22);
  }

  if (!isMyTurn()) {
    drawText("You can buy and sell on your turn", OVERLAY_X, 730.f, 24);
    return;
  }
  drawText("One share of " + selected.symbol + " per click", OVERLAY_X, 730.f,
           24);
  Json args;
  args["symbol"] = selected.symbol;
  args["quantity"] = 1;
  if (clicked(buyStockButton)) {
    send("buyStock", args);
  }
  if (clicked(sellStockButton)) {
    send("sellStock", args);
  }
}

void GameScreen::drawProperties() {
  drawOverlay("My Properties");
  int seat = actingPlayer();
  int row = 0;
  for (int spot = 0; spot < static_cast<int>(view.squares.size()); spot++) {
    const SquareView &square = view.squares[spot];
    if (square.ownerSeat != seat || row >= PROPERTY_ROWS * 2) {
      continue;
    }
    sf::FloatRect area({row < PROPERTY_ROWS ? OVERLAY_X : 606.f,
                        146.f + (row % PROPERTY_ROWS) * 40.f},
                       {380.f, 36.f});
    // -1 means nothing is selected yet, so the first owned property is picked
    if (clickedArea(area) || propertyIndex == -1) {
      propertyIndex = spot;
    }
    sf::RectangleShape line(area.size);
    line.setPosition(area.position);
    line.setFillColor(spot == propertyIndex ? SELECTED_COLOR : ROW_COLOR);
    window.draw(line);
    std::string state;
    if (square.mortgaged) {
      state = "mortgaged";
    } else if (square.houses == 5) {
      state = "hotel";
    } else if (square.houses > 0) {
      state = std::to_string(square.houses) + " houses";
    }
    drawText(square.name, area.position.x + 8.f, area.position.y + 6.f, 20);
    drawText(state, area.position.x + 270.f, area.position.y + 6.f, 20);
    row++;
  }
  if (row == 0) {
    drawText("You don't own any properties yet.", 420.f, 400.f, 26);
    return;
  }
  if (propertyIndex < 0 || view.squares[propertyIndex].ownerSeat != seat) {
    propertyIndex = -1;
    return;
  }

  const SquareView &selected = view.squares[propertyIndex];
  std::string costs = "Mortgage $" + std::to_string(selected.price / 2);
  if (selected.buildCost > 0) {
    costs += "   House $" + std::to_string(selected.buildCost);
  }
  drawText(selected.name + "   " + costs, OVERLAY_X, 730.f, 24);
  if (!isMyTurn()) {
    return;
  }
  Json args;
  args["spaceIndex"] = propertyIndex;
  if (selected.mortgaged) {
    if (clicked(unmortgageButton)) {
      send("unmortgageProperty", args);
    }
    return;
  }
  if (selected.houses == 0 && clicked(mortgageButton)) {
    send("mortgageProperty", args);
  }
  if (selected.buildCost > 0 && selected.houses < 5 && clicked(buildButton)) {
    send("buildHouse", args);
  }
  if (selected.houses > 0 && clicked(sellHouseButton)) {
    send("sellHouse", args);
  }
}

void GameScreen::drawWinner() {
  drawPanel(sf::FloatRect({360.f, 340.f}, {480.f, 220.f}), PANEL_COLOR);
  drawText("Game over", 500.f, 360.f, 48);
  drawText(playerName(view.winnerSeat) + " wins!", 440.f, 450.f, 40);
}

void GameScreen::drawGameButtons() {
  if (!view.pending.cardText.empty()) {
    drawBoardPanel(594.f, 40.f);
    drawText(view.pending.cardText, TEXT_X, 602.f, 20);
  }
  drawBoardPanel(640.f, 135.f);
  if (view.d1 > 0) {
    drawText("Dice: " + std::to_string(view.d1) + " + " +
                 std::to_string(view.d2),
             TEXT_X, 690.f, 22);
  }
  if (clicked(menuButton)) {
    screen = MENU;
  }
  if (view.pending.kind == "MarketOpenBurst") {
    drawText("Market open! " + std::to_string(view.pending.ticksRemaining) +
                 " ticks left",
             TEXT_X, 650.f, 26);
  } else if (view.pending.kind == "BuyDecision") {
    drawText(playerName(view.pending.seat) + ": buy " +
                 spotName(view.pending.spaceIndex) + " for $" +
                 std::to_string(view.pending.amount) + "?",
             TEXT_X, 650.f, 26);
  } else if (view.currentSeat < static_cast<int>(view.players.size()) &&
             view.players[view.currentSeat].cash < 0) {
    drawText(playerName(view.currentSeat) + " is in debt: raise cash or lose",
             TEXT_X, 650.f, 26);
  } else {
    drawText(playerName(view.currentSeat) + "'s turn", TEXT_X, 650.f, 26);
  }
  if (!isMyTurn()) {
    return;
  }
  if (view.pending.kind == "BuyDecision") {
    if (clicked(buyButton)) {
      send("buyProperty");
    }
    if (clicked(declineButton)) {
      send("declineProperty");
    }
    return;
  }
  if (view.pending.kind != "None") {
    return;
  }
  if (clicked(rollButton)) {
    send("rollDice");
  }
  if (clicked(endButton)) {
    send("endTurn");
  }
  int seat = actingPlayer();
  if (seat < static_cast<int>(view.players.size()) &&
      view.players[seat].inJail && clicked(jailButton)) {
    send("payJailFine");
  }
}

void GameScreen::drawAuction() {
  drawBoardPanel(560.f, 215.f);
  std::string high = view.pending.creditorSeat >= 0
                         ? "$" + std::to_string(view.pending.amount) + " by " +
                               playerName(view.pending.creditorSeat)
                         : "no bids yet";
  drawText("Auction for " + spotName(view.pending.spaceIndex) + ": " + high,
           TEXT_X, 572.f, 26);
  if (view.pending.seat != actingPlayer()) {
    drawText(playerName(view.pending.seat) + " is bidding", TEXT_X, 612.f, 26);
    return;
  }
  drawText("Your bid: $" + std::to_string(view.pending.amount + BID_STEP),
           TEXT_X, 612.f, 26);
  if (clicked(bidButton)) {
    send("auctionBid");
  }
  if (clicked(pullOutButton)) {
    send("auctionPullOut");
  }
}

void GameScreen::drawTradeMenu() {
  drawOverlay("Trade");
  if (!isMyTurn() || view.pending.kind != "None" || view.players.size() < 2) {
    drawText("You can propose a trade on your turn", OVERLAY_X, 160.f, 24);
    return;
  }
  int seat = actingPlayer();
  if (tradePartner < 0 || tradePartner == seat) {
    tradePartner = nextTradePartner(seat);
    tradeWant = nextOwned(tradePartner, -1);
  }
  drawText("Offer money for another player's property", OVERLAY_X, 160.f, 24);
  drawText("Player: " + playerName(tradePartner), OVERLAY_X, 230.f, 28);
  drawText("Property: " + spotName(tradeWant), OVERLAY_X, 300.f, 28);
  drawText("You pay: $" + std::to_string(tradeCash), OVERLAY_X, 370.f, 28);
  if (clicked(partnerButton)) {
    tradePartner = nextTradePartner(tradePartner);
    tradeWant = nextOwned(tradePartner, -1);
  }
  if (clicked(wantButton)) {
    tradeWant = nextOwned(tradePartner, tradeWant);
    if (tradeWant == -1) {
      tradeWant = nextOwned(tradePartner, -1);
    }
  }
  if (clicked(cashUpButton) &&
      tradeCash + TRADE_CASH_STEP <= view.players[seat].cash) {
    tradeCash += TRADE_CASH_STEP;
  }
  if (clicked(cashDownButton) && tradeCash >= TRADE_CASH_STEP) {
    tradeCash -= TRADE_CASH_STEP;
  }
  if (tradeWant == -1) {
    drawText(playerName(tradePartner) + " has nothing to trade", OVERLAY_X,
             480.f, 24);
    return;
  }
  if (clicked(offerButton)) {
    Json args;
    args["targetSeat"] = tradePartner;
    args["spaceIndex"] = -1;
    args["otherSpaceIndex"] = tradeWant;
    args["amount"] = tradeCash;
    send("proposeTrade", args);
    screen = BOARD;
  }
}

void GameScreen::drawTradeOffer() {
  drawBoardPanel(560.f, 215.f);
  int from = view.pending.creditorSeat;
  std::string cash = view.pending.amount >= 0
                         ? "pays $" + std::to_string(view.pending.amount)
                         : "asks $" + std::to_string(-view.pending.amount);
  drawText(playerName(from) + " offers " + playerName(view.pending.seat) +
               " a trade",
           TEXT_X, 572.f, 26);
  drawText("Gives: " + spotName(view.pending.spaceIndex) + "   Wants: " +
               spotName(view.pending.otherSpaceIndex) + "   " + cash,
           TEXT_X, 612.f, 22);
  if (view.pending.seat == actingPlayer()) {
    if (clicked(acceptButton)) {
      send("acceptTrade");
    }
    if (clicked(rejectButton)) {
      send("rejectTrade");
    }
  } else if (from == actingPlayer() && clicked(cancelButton)) {
    send("rejectTrade");
  }
}

void GameScreen::drawPanel(sf::FloatRect area, sf::Color fill) {
  sf::RectangleShape panel(area.size);
  panel.setPosition(area.position);
  panel.setFillColor(fill);
  panel.setOutlineThickness(3.f);
  panel.setOutlineColor(OUTLINE_COLOR);
  window.draw(panel);
}

void GameScreen::drawBoardPanel(float y, float height) {
  drawPanel(sf::FloatRect({309.f, y}, {578.f, height}), BOARD_PANEL_COLOR);
}

void GameScreen::send(const std::string &action, const Json &args) {
  session.sendAction(action, args, debug ? actingPlayer() : -1);
}

// debug allows one player to control both players actions
int GameScreen::actingPlayer() const {
  if (!debug) {
    return session.getPlayer();
  }
  if (view.pending.kind == "Auction" || view.pending.kind == "Trade") {
    return view.pending.seat;
  }
  return view.currentSeat;
}

void GameScreen::drawText(const std::string &text, float x, float y,
                          unsigned int size, sf::Color color) {
  sf::Text label(font, text, size);
  label.setFillColor(color);
  label.setPosition({x, y});
  window.draw(label);
}

bool GameScreen::clicked(Button &button) {
  button.update(window);
  button.render(window);
  // a button that was hidden last frame has stale mouse state, so a click
  // still held from another button must not carry over to it
  return button.ispressed() && !mouseWasDown;
}

bool GameScreen::clickedArea(sf::FloatRect area) {
  sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
  return sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) && !mouseWasDown &&
         area.contains(mouse);
}

int GameScreen::sharesOwned(const std::string &symbol) const {
  int seat = actingPlayer();
  if (seat < 0 || seat >= static_cast<int>(view.players.size())) {
    return 0;
  }
  for (const HoldingView &holding : view.players[seat].holdings) {
    if (holding.symbol == symbol) {
      return holding.shares;
    }
  }
  return 0;
}

// while a trade is pending the proposer can only wait for the answer
bool GameScreen::isMyTurn() const {
  return actingPlayer() >= 0 && actingPlayer() == view.currentSeat &&
         view.pending.kind != "Trade";
}

std::string GameScreen::playerName(int seat) const {
  if (seat < 0 || seat >= static_cast<int>(view.players.size())) {
    return "nobody";
  }
  return view.players[seat].name;
}

std::string GameScreen::spotName(int spot) const {
  if (spot < 0 || spot >= static_cast<int>(view.squares.size())) {
    return "nothing";
  }
  return view.squares[spot].name;
}

int GameScreen::nextOwned(int seat, int after) const {
  for (int spot = after + 1; spot < static_cast<int>(view.squares.size());
       spot++) {
    if (view.squares[spot].ownerSeat == seat &&
        view.squares[spot].houses == 0) {
      return spot;
    }
  }
  return -1;
}

int GameScreen::nextTradePartner(int after) const {
  int count = static_cast<int>(view.players.size());
  for (int step = 1; step <= count; step++) {
    int seat = (after + step) % count;
    if (seat != view.currentSeat && !view.players[seat].bankrupt) {
      return seat;
    }
  }
  return after;
}
