#include "RulesGame.h"

#include "../group.h"

const int SQUARE_COUNT = 40;
// free parking doubles as the market open square so the board stays as is
const int MARKET_OPEN_SPOT = 20;
const int JAIL_SPOT = 10;
const int HISTORY_CAP = 100;

RulesGame::RulesGame(const GameConfig &newConfig)
    : config(newConfig), pSpaces(std::make_unique<Spaces>()),
      pDeck(std::make_unique<Deck>()),
      pGroup(
          std::make_unique<Group>(pSpaces.get(), pDeck.get(),
                                  static_cast<int>(newConfig.players.size()))),
      burstTicks(0) {
  recordPrices();
}

RulesGame::~RulesGame() {}

ActionResult RulesGame::apply(int seat, const std::string &action,
                              const ActionArgs &args) {
  if (isFinished()) {
    return {false, "GAME_OVER"};
  }
  if (seat < 0 || seat >= pGroup->getPlayerCount()) {
    return {false, "BAD_SEAT"};
  }
  bool isTrade = action == "buyStock" || action == "sellStock";
  if (burstTicks > 0 && !isTrade) {
    return {false, "MARKET_OPEN"};
  }
  if (seat != pGroup->getCurrentPlayer()) {
    return {false, "NOT_YOUR_TURN"};
  }

  if (action == "rollDice") {
    return roll(seat);
  }
  if (action == "buyProperty") {
    int spot = pGroup->getPendingSpot();
    if (spot < 0) {
      return {false, "NOTHING_TO_BUY"};
    }
    int cost = pGroup->getSpace(spot).cost;
    if (!pGroup->confirmBuy()) {
      return {false, "INSUFFICIENT_FUNDS"};
    }
    GameEvent bought;
    bought.type = "bought";
    bought.seat = seat;
    bought.to = spot;
    bought.amount = cost;
    emit(bought);
    return {true, ""};
  }
  if (action == "declineProperty") {
    if (!pGroup->declineBuy()) {
      return {false, "NOTHING_TO_BUY"};
    }
    GameEvent declined;
    declined.type = "declined";
    declined.seat = seat;
    emit(declined);
    return {true, ""};
  }
  if (action == "payJailFine") {
    if (!pGroup->payJail()) {
      return {false, "NOT_IN_JAIL"};
    }
    GameEvent left;
    left.type = "leftJail";
    left.seat = seat;
    left.amount = 50;
    emit(left);
    return {true, ""};
  }
  if (action == "endTurn") {
    if (!pGroup->endTurn()) {
      return {false, pGroup->getPending() != PENDING_NONE ? "DECIDE_FIRST"
                                                          : "ROLL_FIRST"};
    }
    if (isFinished()) {
      GameEvent over;
      over.type = "gameOver";
      over.seat = pGroup->isGameOver();
      emit(over);
    } else {
      GameEvent start;
      start.type = "turnStart";
      start.seat = pGroup->getCurrentPlayer();
      emit(start);
    }
    return {true, ""};
  }
  if (isTrade) {
    if (args.symbol.empty()) {
      return {false, "BAD_ARGS"};
    }
    if (args.quantity <= 0) {
      return {false, "BAD_QTY"};
    }
    bool isBuy = action == "buyStock";
    int before = pGroup->getPlayer(seat).money;
    bool done = isBuy ? pGroup->buyStock(args.symbol, args.quantity)
                      : pGroup->sellStock(args.symbol, args.quantity);
    if (!done) {
      return {false, isBuy ? "INSUFFICIENT_FUNDS" : "INSUFFICIENT_SHARES"};
    }
    GameEvent trade;
    trade.type = "stockTrade";
    trade.seat = seat;
    trade.text = args.symbol;
    trade.d1 = args.quantity;
    trade.amount = before - pGroup->getPlayer(seat).money;
    trade.flag = isBuy;
    emit(trade);
    return {true, ""};
  }
  return {false, "UNKNOWN_ACTION"};
}

ActionResult RulesGame::roll(int seat) {
  // Group does not report what happened, so the state before and after the
  // roll is compared to build the events the client animates
  const Player &before = pGroup->getPlayer(seat);
  int from = before.space % SQUARE_COUNT;
  bool wasInJail = before.inJail != -1;
  int moneyBefore = before.money;
  int d1 = Money::getRandom(1, 6);
  int d2 = Money::getRandom(1, 6);
  if (!pGroup->rollDice(d1, d2)) {
    return {false, pGroup->getPending() == PENDING_BUY ? "DECIDE_FIRST"
                                                       : "ALREADY_ROLLED"};
  }

  GameEvent rolled;
  rolled.type = "rolled";
  rolled.seat = seat;
  rolled.d1 = d1;
  rolled.d2 = d2;
  emit(rolled);

  const Player &after = pGroup->getPlayer(seat);
  int to = after.space % SQUARE_COUNT;
  if (to != from) {
    GameEvent moved;
    moved.type = "moved";
    moved.seat = seat;
    moved.from = from;
    moved.to = to;
    moved.flag = to < from;
    emit(moved);
  }
  if (!wasInJail && after.inJail != -1) {
    GameEvent jailed;
    jailed.type = "toJail";
    jailed.seat = seat;
    emit(jailed);
  }
  if (after.money != moneyBefore) {
    GameEvent cash;
    cash.type = after.money > moneyBefore ? "collected" : "paid";
    cash.seat = seat;
    cash.amount = after.money > moneyBefore ? after.money - moneyBefore
                                            : moneyBefore - after.money;
    emit(cash);
  }
  if (to == MARKET_OPEN_SPOT && after.inJail == -1 && to != from) {
    burstTicks = config.marketOpenTicks;
    GameEvent started;
    started.type = "marketOpenStart";
    started.seat = seat;
    emit(started);
  }
  recordPrices();
  return {true, ""};
}

bool RulesGame::isBurstPending() const { return burstTicks > 0; }

void RulesGame::tickBurst() {
  if (burstTicks <= 0) {
    return;
  }
  std::map<std::string, int> before;
  for (const auto &pair : Portfolio::getAvailableStocks()) {
    before[pair.first] = pair.second.currentPrice;
  }
  Portfolio::tickMarket();
  burstTicks--;
  recordPrices();

  GameEvent tick;
  tick.type = "marketTick";
  for (const auto &pair : Portfolio::getAvailableStocks()) {
    tick.changes.push_back(
        {pair.first, pair.second.currentPrice - before[pair.first]});
  }
  emit(tick);
  if (burstTicks == 0) {
    GameEvent end;
    end.type = "marketOpenEnd";
    emit(end);
  }
}

bool RulesGame::isFinished() const { return pGroup->isGameOver() != -1; }

int RulesGame::getCurrentSeat() const { return pGroup->getCurrentPlayer(); }

GameView RulesGame::getView() const {
  GameView view;
  view.phase = isFinished() ? "GameOver" : "Playing";
  view.currentSeat = pGroup->getCurrentPlayer();
  view.seed = config.seed;
  view.roundLimit = config.roundLimit;
  view.d1 = pGroup->getLastRollOne();
  view.d2 = pGroup->getLastRollTwo();

  if (burstTicks > 0) {
    view.pending.kind = "MarketOpenBurst";
    view.pending.ticksRemaining = burstTicks;
  } else if (pGroup->getPending() == PENDING_BUY) {
    view.pending.kind = "BuyDecision";
    view.pending.seat = pGroup->getCurrentPlayer();
    view.pending.spaceIndex = pGroup->getPendingSpot();
    view.pending.amount = pGroup->getSpace(pGroup->getPendingSpot()).cost;
  }

  for (int i = 0; i < pGroup->getPlayerCount(); i++) {
    const Player &player = pGroup->getPlayer(i);
    PlayerView entry;
    entry.seat = i;
    entry.name = config.players[i].name;
    entry.colorIndex = config.players[i].colorIndex;
    entry.isBot = config.players[i].isBot;
    entry.cash = player.money;
    entry.position = player.space % SQUARE_COUNT;
    entry.inJail = player.inJail != -1;
    entry.jailTurns = player.inJail > 0 ? player.inJail : 0;
    entry.bankrupt = player.money < 0;
    entry.netWorth = player.playerPortfolio.calculateNetWorth(player.money);
    for (const auto &pair : Portfolio::getAvailableStocks()) {
      int shares = player.playerPortfolio.getShareCount(pair.first);
      if (shares > 0) {
        HoldingView holding;
        holding.symbol = pair.first;
        holding.shares = shares;
        entry.holdings.push_back(holding);
      }
    }
    view.players.push_back(entry);
  }

  for (int spot = 0; spot < SQUARE_COUNT; spot++) {
    const propertyData &space = pGroup->getSpace(spot);
    SquareView square;
    square.ownerSeat = space.owner;
    square.houses = space.timesBuilt;
    square.mortgaged = space.isMortgaged;
    view.squares.push_back(square);
  }

  for (const auto &pair : Portfolio::getAvailableStocks()) {
    StockView stock;
    stock.symbol = pair.first;
    stock.price = pair.second.currentPrice;
    auto found = priceHistory.find(pair.first);
    if (found != priceHistory.end()) {
      stock.history = found->second;
      if (stock.history.size() >= 2) {
        int previous = stock.history[stock.history.size() - 2];
        stock.lastPercent =
            previous > 0 ? (stock.price - previous) * 100 / previous : 0;
      }
    }
    view.stocks.push_back(stock);
  }
  return view;
}

std::vector<GameEvent> RulesGame::takeEvents() {
  std::vector<GameEvent> taken = events;
  events.clear();
  return taken;
}

void RulesGame::recordPrices() {
  for (const auto &pair : Portfolio::getAvailableStocks()) {
    std::vector<int> &history = priceHistory[pair.first];
    if (history.empty() || history.back() != pair.second.currentPrice) {
      history.push_back(pair.second.currentPrice);
      if (static_cast<int>(history.size()) > HISTORY_CAP) {
        history.erase(history.begin());
      }
    }
  }
}

void RulesGame::emit(const GameEvent &event) { events.push_back(event); }

std::unique_ptr<Game> RulesGameFactory::create(const GameConfig &config) {
  return std::make_unique<RulesGame>(config);
}
