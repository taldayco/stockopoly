#include "RulesGame.h"

#include "../group.h"

const int SQUARE_COUNT = 40;
// free parking doubles as the market open square so the board stays as is
const int MARKET_OPEN_SPOT = 20;
const int JAIL_SPOT = 10;
const int HISTORY_CAP = 100;
// the market runs this long before the first turn so the charts open with
// history
const int OPENING_TICKS = 25;

RulesGame::RulesGame(const GameConfig &newConfig)
    : config(newConfig), pSpaces(std::make_unique<Spaces>()),
      pDeck(std::make_unique<Deck>()),
      pGroup(
          std::make_unique<Group>(pSpaces.get(), pDeck.get(),
                                  static_cast<int>(newConfig.players.size()))),
      burstTicks(0), winnerSeat(-1) {
  recordPrices();
  for (int i = 0; i < OPENING_TICKS; i++) {
    Portfolio::tickMarket();
    recordPrices();
  }
}

RulesGame::~RulesGame() {}

ActionResult RulesGame::apply(int seat, const std::string &action,
                              const ActionArgs &args) {
  // the game ends when one player finishes a turn bankrupt and the other one
  // wins. this will need to change when adding support for more than 2 players
  if (isFinished()) {
    return {false, "GAME_OVER"};
  }
  if (seat < 0 || seat >= pGroup->getPlayerCount()) {
    return {false, "BAD_SEAT"};
  }
  if (action == "auctionBid" || action == "auctionPullOut") {
    bool done = action == "auctionBid" ? pGroup->auctionBid(seat)
                                       : pGroup->auctionPullOut(seat);
    if (!done) {
      return {false, "NOT_YOUR_BID"};
    }
    GameEvent bid;
    bid.type = action;
    bid.seat = seat;
    bid.amount = pGroup->auctionBidAmount;
    emit(bid);
    return {true, ""};
  }
  if (action == "acceptTrade" || action == "rejectTrade") {
    bool done = action == "acceptTrade" ? pGroup->acceptTrade(seat)
                                        : pGroup->rejectTrade(seat);
    if (!done) {
      return {false, "NO_TRADE"};
    }
    GameEvent answer;
    answer.type = action;
    answer.seat = seat;
    emit(answer);
    return {true, ""};
  }
  bool isTrade = action == "buyStock" || action == "sellStock";
  if (burstTicks > 0 && !isTrade) {
    return {false, "MARKET_OPEN"};
  }
  if (seat != pGroup->getCurrentPlayer()) {
    return {false, "NOT_YOUR_TURN"};
  }
  if (action == "mortgageProperty" || action == "unmortgageProperty" ||
      action == "buildHouse" || action == "sellHouse") {
    return changeProperty(seat, action, args.spaceIndex);
  }
  if (action == "proposeTrade") {
    if (!pGroup->proposeTrade(args.targetSeat, args.spaceIndex,
                              args.otherSpaceIndex, args.amount)) {
      return {false, "BAD_TRADE"};
    }
    GameEvent proposed;
    proposed.type = "tradeProposed";
    proposed.seat = seat;
    proposed.otherSeat = args.targetSeat;
    emit(proposed);
    return {true, ""};
  }

  if (action == "rollDice") {
    return roll(seat);
  }
  if (action == "buyProperty") {
    if (!pGroup->purchasePending) {
      return {false, "NOTHING_TO_BUY"};
    }
    int spot = pGroup->pendingProperty.spotID;
    int cost = pGroup->pendingProperty.cost;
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
      return {false, pGroup->isBusy() ? "DECIDE_FIRST" : "ROLL_FIRST"};
    }
    // only checked here so a player in debt gets the rest of the turn to raise
    // cash
    winnerSeat = pGroup->isGameOver();
    Portfolio::tickMarket();
    recordPrices();
    GameEvent start;
    start.type = "turnStart";
    start.seat = pGroup->getCurrentPlayer();
    emit(start);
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

ActionResult RulesGame::changeProperty(int seat, const std::string &action,
                                       int spot) {
  bool done = false;
  if (action == "mortgageProperty") {
    done = pGroup->mortgageProperty(spot);
  } else if (action == "unmortgageProperty") {
    done = pGroup->unmortgageProperty(spot);
  } else if (action == "buildHouse") {
    done = pGroup->buildHouse(spot);
  } else {
    done = pGroup->sellHouse(spot);
  }
  if (!done) {
    return {false, "NOT_ALLOWED"};
  }
  GameEvent changed;
  changed.type = action;
  changed.seat = seat;
  changed.to = spot;
  emit(changed);
  return {true, ""};
}

ActionResult RulesGame::roll(int seat) {
  // Group does not report what happened, so the state before and after the
  // roll is compared to build the events
  const Player &before = pGroup->getPlayer(seat);
  int from = before.space % SQUARE_COUNT;
  bool wasInJail = before.inJail != -1;
  int moneyBefore = before.money;
  int d1 = Money::getRandom(1, 6);
  int d2 = Money::getRandom(1, 6);
  if (!pGroup->rollDice(d1, d2)) {
    return {false, pGroup->isBusy() ? "DECIDE_FIRST" : "ALREADY_ROLLED"};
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

bool RulesGame::isFinished() const { return winnerSeat != -1; }

int RulesGame::getCurrentPlayer() const { return pGroup->getCurrentPlayer(); }

GameView RulesGame::getView() const {
  GameView view;
  view.phase = "Playing";
  view.currentSeat = pGroup->getCurrentPlayer();
  view.seed = config.seed;
  view.roundLimit = config.roundLimit;
  view.d1 = pGroup->lastRollOne;
  view.d2 = pGroup->lastRollTwo;
  view.winnerSeat = winnerSeat;

  if (burstTicks > 0) {
    view.pending.kind = "MarketOpenBurst";
    view.pending.ticksRemaining = burstTicks;
  } else if (pGroup->purchasePending) {
    view.pending.kind = "BuyDecision";
    view.pending.seat = pGroup->pendingPlayer;
    view.pending.spaceIndex = pGroup->pendingProperty.spotID;
    view.pending.amount = pGroup->pendingProperty.cost;
  } else if (pGroup->auctionPending) {
    view.pending.kind = "Auction";
    view.pending.seat = pGroup->auctionTurn;
    view.pending.spaceIndex = pGroup->auctionSpot;
    view.pending.amount = pGroup->auctionBidAmount;
    view.pending.creditorSeat = pGroup->auctionBidder;
  } else if (pGroup->tradePending) {
    view.pending.kind = "Trade";
    view.pending.seat = pGroup->tradeTo;
    view.pending.creditorSeat = pGroup->tradeFrom;
    view.pending.spaceIndex = pGroup->tradeGiveSpot;
    view.pending.otherSpaceIndex = pGroup->tradeWantSpot;
    view.pending.amount = pGroup->tradeCash;
  }

  view.pending.cardText = pGroup->lastCard;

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
    // Spaces reuses one struct while filling the board, so squares that are not
    // properties still hold the name and build cost of the one before them
    bool ownable = space.type == 5 || space.type == 6 || space.type == 7;
    square.name = ownable ? space.name : "";
    square.ownerSeat = space.owner;
    square.price = space.cost;
    square.buildCost = space.type == 5 ? space.buildCost : 0;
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
    history.push_back(pair.second.currentPrice);
    if (static_cast<int>(history.size()) > HISTORY_CAP) {
      history.erase(history.begin());
    }
  }
}

void RulesGame::emit(const GameEvent &event) { events.push_back(event); }

std::unique_ptr<Game> RulesGameFactory::create(const GameConfig &config) {
  return std::make_unique<RulesGame>(config);
}
