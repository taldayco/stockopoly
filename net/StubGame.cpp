#include "StubGame.h"

const int SQUARE_COUNT = 40;
const int STARTING_CASH = 1500;
const int STUB_SHARE_PRICE = 10;

StubGame::StubGame(const GameConfig &newConfig)
    : config(newConfig), rng(newConfig.seed), currentSeat(0), round(0),
      burstTicks(0), finished(false), nextD1(0), nextD2(0),
      cash(newConfig.players.size(), STARTING_CASH),
      position(newConfig.players.size(), 0) {}

ActionResult StubGame::apply(int seat, const std::string &action,
                             const ActionArgs &args) {
  if (finished) {
    return {false, "GAME_OVER"};
  }
  if (seat < 0 || seat >= static_cast<int>(config.players.size())) {
    return {false, "BAD_SEAT"};
  }
  bool isTrade = action == "buyStock" || action == "sellStock";
  if (burstTicks > 0 && !isTrade) {
    return {false, "MARKET_OPEN"};
  }
  if (seat != currentSeat) {
    return {false, "NOT_YOUR_TURN"};
  }
  if (action == "rollDice") {
    rollDice(seat);
    return {true, ""};
  }
  if (action == "endTurn") {
    endTurn();
    return {true, ""};
  }
  if (isTrade) {
    return trade(seat, action, args);
  }
  return {false, "UNKNOWN_ACTION"};
}

void StubGame::rollDice(int seat) {
  int d1 = nextD1 > 0 ? nextD1 : 1 + rng.below(6);
  int d2 = nextD2 > 0 ? nextD2 : 1 + rng.below(6);
  nextD1 = 0;
  nextD2 = 0;
  int from = position[seat];
  int to = (from + d1 + d2) % SQUARE_COUNT;
  position[seat] = to;

  GameEvent rolled;
  rolled.type = "rolled";
  rolled.seat = seat;
  rolled.d1 = d1;
  rolled.d2 = d2;
  emit(rolled);

  GameEvent moved;
  moved.type = "moved";
  moved.seat = seat;
  moved.from = from;
  moved.to = to;
  emit(moved);

  if (to == 4 || to == 20 || to == 38) {
    burstTicks = config.marketOpenTicks;
    GameEvent started;
    started.type = "marketOpenStart";
    started.seat = seat;
    emit(started);
  }
}

void StubGame::endTurn() {
  int playerCount = static_cast<int>(config.players.size());
  currentSeat = (currentSeat + 1) % playerCount;
  if (currentSeat == 0) {
    round++;
    if (config.roundLimit > 0 && round >= config.roundLimit) {
      finished = true;
      GameEvent over;
      over.type = "gameOver";
      emit(over);
      return;
    }
  }
  GameEvent start;
  start.type = "turnStart";
  start.seat = currentSeat;
  emit(start);
}

ActionResult StubGame::trade(int seat, const std::string &action,
                             const ActionArgs &args) {
  if (args.symbol.empty()) {
    return {false, "BAD_ARGS"};
  }
  if (args.quantity <= 0) {
    return {false, "BAD_QTY"};
  }
  int total = STUB_SHARE_PRICE * args.quantity;
  bool isBuy = action == "buyStock";
  if (isBuy) {
    if (cash[seat] < total) {
      return {false, "INSUFFICIENT_FUNDS"};
    }
    cash[seat] -= total;
  } else {
    cash[seat] += total;
  }

  GameEvent tradeEvent;
  tradeEvent.type = "stockTrade";
  tradeEvent.seat = seat;
  tradeEvent.text = args.symbol;
  tradeEvent.d1 = args.quantity;
  tradeEvent.amount = total;
  tradeEvent.flag = isBuy;
  emit(tradeEvent);
  return {true, ""};
}

bool StubGame::isBurstPending() const { return burstTicks > 0; }

void StubGame::tickBurst() {
  if (burstTicks <= 0) {
    return;
  }
  burstTicks--;

  GameEvent tick;
  tick.type = "marketTick";
  tick.changes.push_back({"TECH", 5});
  tick.changes.push_back({"OIL", -10});
  emit(tick);

  if (burstTicks == 0) {
    GameEvent end;
    end.type = "marketOpenEnd";
    emit(end);
  }
}

bool StubGame::isFinished() const { return finished; }

int StubGame::getCurrentPlayer() const { return currentSeat; }

GameView StubGame::getView() const {
  GameView view;
  view.phase = finished ? "GameOver" : "Playing";
  view.round = round;
  view.currentSeat = currentSeat;
  view.seed = config.seed;
  view.roundLimit = config.roundLimit;
  view.pending.kind = burstTicks > 0 ? "MarketOpenBurst" : "None";
  view.pending.ticksRemaining = burstTicks;
  for (size_t i = 0; i < config.players.size(); i++) {
    PlayerView player;
    player.seat = static_cast<int>(i);
    player.name = config.players[i].name;
    player.colorIndex = config.players[i].colorIndex;
    player.isBot = config.players[i].isBot;
    player.cash = cash[i];
    player.position = position[i];
    player.netWorth = cash[i];
    view.players.push_back(player);
  }
  return view;
}

std::vector<GameEvent> StubGame::takeEvents() {
  std::vector<GameEvent> taken = events;
  events.clear();
  return taken;
}

void StubGame::setNextRoll(int newD1, int newD2) {
  nextD1 = newD1;
  nextD2 = newD2;
}

void StubGame::emit(const GameEvent &event) { events.push_back(event); }

StubGameFactory::StubGameFactory() : pLastGame(nullptr) {}

std::unique_ptr<Game> StubGameFactory::create(const GameConfig &config) {
  std::unique_ptr<StubGame> pGame = std::make_unique<StubGame>(config);
  pLastGame = pGame.get();
  return pGame;
}

StubGame *StubGameFactory::getLastGame() const { return pLastGame; }
