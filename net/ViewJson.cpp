#include "ViewJson.h"

static Json holdingToJson(const HoldingView &holding) {
  Json json;
  json["symbol"] = holding.symbol;
  json["shares"] = holding.shares;
  json["costBasis"] = holding.costBasis;
  return json;
}

static HoldingView holdingFromJson(const Json &json) {
  HoldingView holding;
  holding.symbol = getString(json, "symbol");
  holding.shares = getInt(json, "shares");
  holding.costBasis = getInt(json, "costBasis");
  return holding;
}

static Json playerToJson(const PlayerView &player) {
  Json json;
  json["seat"] = player.seat;
  json["name"] = player.name;
  json["colorIndex"] = player.colorIndex;
  json["cash"] = player.cash;
  json["position"] = player.position;
  json["inJail"] = player.inJail;
  json["jailTurns"] = player.jailTurns;
  json["jailCards"] = player.jailCards;
  json["bankrupt"] = player.bankrupt;
  json["isBot"] = player.isBot;
  json["netWorth"] = player.netWorth;
  json["holdings"] = Json::array();
  for (const HoldingView &holding : player.holdings) {
    json["holdings"].push_back(holdingToJson(holding));
  }
  return json;
}

static PlayerView playerFromJson(const Json &json) {
  PlayerView player;
  player.seat = getInt(json, "seat");
  player.name = getString(json, "name");
  player.colorIndex = getInt(json, "colorIndex");
  player.cash = getInt(json, "cash");
  player.position = getInt(json, "position");
  player.inJail = getBool(json, "inJail");
  player.jailTurns = getInt(json, "jailTurns");
  player.jailCards = getInt(json, "jailCards");
  player.bankrupt = getBool(json, "bankrupt");
  player.isBot = getBool(json, "isBot");
  player.netWorth = getInt(json, "netWorth");
  if (json.contains("holdings") && json["holdings"].is_array()) {
    for (const Json &holding : json["holdings"]) {
      player.holdings.push_back(holdingFromJson(holding));
    }
  }
  return player;
}

static Json squareToJson(const SquareView &square) {
  Json json;
  json["name"] = square.name;
  json["ownerSeat"] = square.ownerSeat;
  json["price"] = square.price;
  json["buildCost"] = square.buildCost;
  json["houses"] = square.houses;
  json["mortgaged"] = square.mortgaged;
  return json;
}

static SquareView squareFromJson(const Json &json) {
  SquareView square;
  square.ownerSeat = getInt(json, "ownerSeat", -1);
  square.name = getString(json, "name");
  square.price = getInt(json, "price");
  square.buildCost = getInt(json, "buildCost");
  square.houses = getInt(json, "houses");
  square.mortgaged = getBool(json, "mortgaged");
  return square;
}

static Json stockToJson(const StockView &stock) {
  Json json;
  json["symbol"] = stock.symbol;
  json["price"] = stock.price;
  json["lastPercent"] = stock.lastPercent;
  json["history"] = stock.history;
  return json;
}

static StockView stockFromJson(const Json &json) {
  StockView stock;
  stock.symbol = getString(json, "symbol");
  stock.price = getInt(json, "price");
  stock.lastPercent = getInt(json, "lastPercent");
  if (json.contains("history") && json["history"].is_array()) {
    for (const Json &price : json["history"]) {
      if (price.is_number_integer()) {
        stock.history.push_back(price.get<int>());
      }
    }
  }
  return stock;
}

static Json pendingToJson(const PendingView &pending) {
  Json json;
  json["kind"] = pending.kind;
  json["seat"] = pending.seat;
  json["spaceIndex"] = pending.spaceIndex;
  json["otherSpaceIndex"] = pending.otherSpaceIndex;
  json["cardText"] = pending.cardText;
  json["amount"] = pending.amount;
  json["creditorSeat"] = pending.creditorSeat;
  json["ticksRemaining"] = pending.ticksRemaining;
  return json;
}

static PendingView pendingFromJson(const Json &json) {
  PendingView pending;
  pending.kind = getString(json, "kind", "None");
  pending.seat = getInt(json, "seat", -1);
  pending.spaceIndex = getInt(json, "spaceIndex", -1);
  pending.otherSpaceIndex = getInt(json, "otherSpaceIndex", -1);
  pending.cardText = getString(json, "cardText");
  pending.amount = getInt(json, "amount");
  pending.creditorSeat = getInt(json, "creditorSeat", -1);
  pending.ticksRemaining = getInt(json, "ticksRemaining");
  return pending;
}

Json viewToJson(const GameView &view) {
  Json json;
  json["phase"] = view.phase;
  json["round"] = view.round;
  json["currentSeat"] = view.currentSeat;
  json["seed"] = view.seed;
  json["roundLimit"] = view.roundLimit;
  json["d1"] = view.d1;
  json["winnerSeat"] = view.winnerSeat;
  json["d2"] = view.d2;
  json["pending"] = pendingToJson(view.pending);
  json["players"] = Json::array();
  for (const PlayerView &player : view.players) {
    json["players"].push_back(playerToJson(player));
  }
  json["squares"] = Json::array();
  for (const SquareView &square : view.squares) {
    json["squares"].push_back(squareToJson(square));
  }
  json["stocks"] = Json::array();
  for (const StockView &stock : view.stocks) {
    json["stocks"].push_back(stockToJson(stock));
  }
  return json;
}

GameView viewFromJson(const Json &json) {
  GameView view;
  view.phase = getString(json, "phase");
  view.round = getInt(json, "round");
  view.currentSeat = getInt(json, "currentSeat");
  view.winnerSeat = getInt(json, "winnerSeat", -1);
  if (json.is_object() && json.contains("seed") &&
      json["seed"].is_number_unsigned()) {
    view.seed = json["seed"].get<unsigned>();
  }
  view.roundLimit = getInt(json, "roundLimit");
  view.d1 = getInt(json, "d1");
  view.d2 = getInt(json, "d2");
  if (json.is_object() && json.contains("pending")) {
    view.pending = pendingFromJson(json["pending"]);
  }
  if (json.is_object() && json.contains("players") &&
      json["players"].is_array()) {
    for (const Json &player : json["players"]) {
      view.players.push_back(playerFromJson(player));
    }
  }
  if (json.is_object() && json.contains("squares") &&
      json["squares"].is_array()) {
    for (const Json &square : json["squares"]) {
      view.squares.push_back(squareFromJson(square));
    }
  }
  if (json.is_object() && json.contains("stocks") &&
      json["stocks"].is_array()) {
    for (const Json &stock : json["stocks"]) {
      view.stocks.push_back(stockFromJson(stock));
    }
  }
  return view;
}

Json eventToJson(const GameEvent &event) {
  Json json;
  json["type"] = event.type;
  json["seat"] = event.seat;
  json["otherSeat"] = event.otherSeat;
  json["from"] = event.from;
  json["to"] = event.to;
  json["d1"] = event.d1;
  json["d2"] = event.d2;
  json["amount"] = event.amount;
  json["text"] = event.text;
  json["flag"] = event.flag;
  json["changes"] = Json::object();
  for (const std::pair<std::string, int> &change : event.changes) {
    json["changes"][change.first] = change.second;
  }
  return json;
}

GameEvent eventFromJson(const Json &json) {
  GameEvent event;
  event.type = getString(json, "type");
  event.seat = getInt(json, "seat", -1);
  event.otherSeat = getInt(json, "otherSeat", -1);
  event.from = getInt(json, "from", -1);
  event.to = getInt(json, "to", -1);
  event.d1 = getInt(json, "d1");
  event.d2 = getInt(json, "d2");
  event.amount = getInt(json, "amount");
  event.text = getString(json, "text");
  event.flag = getBool(json, "flag");
  if (json.is_object() && json.contains("changes") &&
      json["changes"].is_object()) {
    for (auto it = json["changes"].begin(); it != json["changes"].end(); ++it) {
      if (it.value().is_number_integer()) {
        event.changes.push_back({it.key(), it.value().get<int>()});
      }
    }
  }
  return event;
}

Json eventsToJson(const std::vector<GameEvent> &events) {
  Json json = Json::array();
  for (const GameEvent &event : events) {
    json.push_back(eventToJson(event));
  }
  return json;
}

std::vector<GameEvent> eventsFromJson(const Json &json) {
  std::vector<GameEvent> events;
  if (json.is_array()) {
    for (const Json &event : json) {
      events.push_back(eventFromJson(event));
    }
  }
  return events;
}
