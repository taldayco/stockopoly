#include "Room.h"

#include <set>

#include "Protocol.h"
#include "RoomCode.h"
#include "ViewJson.h"

Room::Room(const std::string &newCode, GameFactory &newFactory, Rng &newRng)
    : code(newCode), factory(newFactory), rng(newRng), hostSeat(-1),
      pGame(nullptr), lastBurstMs(0) {}

std::string Room::getCode() const { return code; }

bool Room::isStarted() const { return pGame != nullptr; }

bool Room::isFinished() const {
  return pGame != nullptr && pGame->isFinished();
}

int Room::getHostPlayer() const { return hostSeat; }

const std::vector<Seat> &Room::getPlayers() const { return seats; }

Game *Room::getGame() const { return pGame.get(); }

int Room::findPlayerByPeer(int peer) const {
  if (peer < 0) {
    return -1;
  }
  for (const Seat &seat : seats) {
    if (!seat.left && seat.peer == peer) {
      return seat.index;
    }
  }
  return -1;
}

bool Room::ownsPlayer(int peer, int seat) const {
  if (peer < 0 || seat < 0 || seat >= static_cast<int>(seats.size())) {
    return false;
  }
  return !seats[seat].left && seats[seat].peer == peer;
}

int Room::countActive() const {
  int count = 0;
  for (const Seat &seat : seats) {
    if (!seat.left) {
      count++;
    }
  }
  return count;
}

int Room::countConnected() const {
  int count = 0;
  for (const Seat &seat : seats) {
    if (!seat.left && seat.connected && !seat.isBot) {
      count++;
    }
  }
  return count;
}

int Room::addPlayer(const std::string &name, int colorIndex, int peer,
                    bool isBot) {
  Seat seat;
  seat.index = static_cast<int>(seats.size());
  seat.name = name;
  seat.colorIndex = colorIndex;
  seat.token = makeToken(rng);
  seat.peer = peer;
  seat.connected = true;
  seat.isBot = isBot;
  seats.push_back(seat);
  if (hostSeat < 0 && !isBot) {
    hostSeat = seat.index;
  }
  return seat.index;
}

bool Room::join(const std::string &name, int colorIndex, int peer,
                std::vector<Outgoing> &out) {
  if (static_cast<int>(seats.size()) >= MAX_SEATS) {
    return false;
  }
  int index = addPlayer(name, colorIndex, peer, false);
  sendJoined(seats[index], out);
  broadcast(lobbyMessage(), out);
  return true;
}

bool Room::rejoin(const std::string &token, int peer,
                  std::vector<Outgoing> &out) {
  for (Seat &seat : seats) {
    if (seat.left || seat.isBot || seat.token != token) {
      continue;
    }
    seat.peer = peer;
    seat.connected = true;
    seat.disconnectedAtMs = 0;
    sendJoined(seat, out);
    if (isStarted()) {
      announce("playerConnected", seat.index, out);
    } else {
      broadcast(lobbyMessage(), out);
    }
    return true;
  }
  return false;
}

void Room::leave(int peer, std::vector<Outgoing> &out) {
  bool any = false;
  for (int i = static_cast<int>(seats.size()) - 1; i >= 0; i--) {
    if (seats[i].left || seats[i].peer != peer || peer < 0) {
      continue;
    }
    any = true;
    if (isStarted()) {
      seats[i].left = true;
      seats[i].connected = false;
      seats[i].peer = -1;
      announce("playerLeft", i, out);
    } else {
      removePlayer(i, out);
    }
  }
  if (!any) {
    return;
  }
  bool hostMissing = hostSeat < 0 ||
                     hostSeat >= static_cast<int>(seats.size()) ||
                     seats[hostSeat].left;
  if (hostMissing) {
    pickHost(out);
  }
  if (!isStarted()) {
    broadcast(lobbyMessage(), out);
  }
}

void Room::onDisconnect(int peer, long long nowMs, std::vector<Outgoing> &out) {
  bool any = false;
  for (Seat &seat : seats) {
    if (seat.left || seat.peer != peer || peer < 0) {
      continue;
    }
    any = true;
    seat.connected = false;
    seat.peer = -1;
    seat.disconnectedAtMs = nowMs;
    if (isStarted()) {
      announce("playerDisconnected", seat.index, out);
    }
  }
  if (any && !isStarted()) {
    broadcast(lobbyMessage(), out);
  }
}

void Room::start(int peer, const Json &message, long long nowMs,
                 std::vector<Outgoing> &out) {
  if (isStarted()) {
    sendTo(peer, makeError(ERR_ALREADY_STARTED, "the game already started"),
           out);
    return;
  }
  int seat = findPlayerByPeer(peer);
  if (seat < 0) {
    sendTo(peer, makeError(ERR_NOT_IN_ROOM, "join the room first"), out);
    return;
  }
  if (seat != hostSeat) {
    sendTo(peer, makeError(ERR_NOT_HOST, "only the host can start"), out);
    return;
  }

  Json locals = Json::array();
  if (message.contains("localPlayers") && message["localPlayers"].is_array()) {
    locals = message["localPlayers"];
  }
  int bots = getInt(message, "fillWithBots");
  int total = countActive() + static_cast<int>(locals.size()) + bots;
  if (total > MAX_SEATS) {
    total = MAX_SEATS;
  }
  if (total < MIN_PLAYERS) {
    sendTo(peer, makeError(ERR_TOO_FEW_PLAYERS, "need at least two players"),
           out);
    return;
  }
  for (const Json &local : locals) {
    if (static_cast<int>(seats.size()) >= MAX_SEATS) {
      break;
    }
    addPlayer(getString(local, "name", "Player"), getInt(local, "colorIndex"),
              peer, false);
  }
  for (int i = 0; i < bots && static_cast<int>(seats.size()) < MAX_SEATS; i++) {
    addPlayer("Bot " + std::to_string(i + 1), static_cast<int>(seats.size()),
              -1, true);
  }

  GameConfig config;
  for (const Seat &s : seats) {
    config.players.push_back({s.name, s.colorIndex, s.isBot});
  }
  int seed = getInt(message, "seed");
  config.seed = seed > 0 ? static_cast<unsigned>(seed)
                         : static_cast<unsigned>(rng.below(1000000000) + 1);
  config.roundLimit = getInt(message, "roundLimit");
  config.marketOpenTicks = getInt(message, "marketOpenTicks", 10);
  if (config.marketOpenTicks < 1) {
    config.marketOpenTicks = 1;
  }
  pGame = factory.create(config);
  lastBurstMs = nowMs;

  GameEvent started;
  started.type = "gameStarted";
  started.text = std::to_string(config.seed);
  broadcast(stateMessage({started}), out);
}

void Room::action(int peer, const Json &message, long long nowMs,
                  std::vector<Outgoing> &out) {
  if (!isStarted()) {
    sendTo(peer, makeError(ERR_NOT_STARTED, "the game has not started"), out);
    return;
  }
  int seat;
  if (message.contains("seat")) {
    seat = getInt(message, "seat", -1);
    if (!ownsPlayer(peer, seat)) {
      sendTo(peer, makeError(ERR_NOT_YOUR_SEAT, "that seat is not yours"), out);
      return;
    }
  } else {
    seat = findPlayerByPeer(peer);
    if (seat < 0) {
      sendTo(peer, makeError(ERR_NOT_IN_ROOM, "join the room first"), out);
      return;
    }
  }
  std::string name = getString(message, "name");
  if (name.empty()) {
    sendTo(peer, makeError(ERR_BAD_MESSAGE, "an action needs a name"), out);
    return;
  }
  Json argsJson = Json::object();
  if (message.contains("args") && message["args"].is_object()) {
    argsJson = message["args"];
  }

  bool wasPending = pGame->isBurstPending();
  ActionResult result = pGame->apply(seat, name, argsFromJson(argsJson));
  if (!result.ok) {
    Json rejected;
    rejected["type"] = MSG_REJECTED;
    rejected["action"] = name;
    rejected["reason"] = result.reason;
    sendTo(peer, rejected, out);
    return;
  }
  // the first tick should come a full interval after the burst starts
  if (!wasPending && pGame->isBurstPending()) {
    lastBurstMs = nowMs;
  }
  broadcast(stateMessage({}), out);
}

void Room::tick(long long nowMs, std::vector<Outgoing> &out) {
  if (isStarted() && !pGame->isFinished() && pGame->isBurstPending() &&
      nowMs - lastBurstMs >= BURST_INTERVAL_MS) {
    pGame->tickBurst();
    lastBurstMs = nowMs;
    broadcast(stateMessage({}), out);
  }

  bool lobbyChanged = false;
  for (int i = static_cast<int>(seats.size()) - 1; i >= 0; i--) {
    Seat &seat = seats[i];
    if (seat.left || seat.connected || seat.isBot ||
        seat.disconnectedAtMs == 0 ||
        nowMs - seat.disconnectedAtMs < REJOIN_WINDOW_MS) {
      continue;
    }
    if (isStarted()) {
      seat.left = true;
      announce("playerLeft", i, out);
    } else {
      removePlayer(i, out);
      lobbyChanged = true;
    }
  }

  if (hostIsGone(nowMs)) {
    if (pickHost(out)) {
      lobbyChanged = !isStarted();
    }
  }
  if (lobbyChanged) {
    broadcast(lobbyMessage(), out);
  }
}

bool Room::hostIsGone(long long nowMs) const {
  if (hostSeat < 0 || hostSeat >= static_cast<int>(seats.size())) {
    return countActive() > 0;
  }
  const Seat &host = seats[hostSeat];
  if (host.left) {
    return true;
  }
  return !host.connected && nowMs - host.disconnectedAtMs >= HOST_HANDOFF_MS;
}

bool Room::pickHost(std::vector<Outgoing> &out) {
  int best = -1;
  for (const Seat &seat : seats) {
    if (!seat.left && !seat.isBot && seat.connected) {
      best = seat.index;
      break;
    }
  }
  if (best < 0) {
    for (const Seat &seat : seats) {
      if (!seat.left && !seat.isBot) {
        best = seat.index;
        break;
      }
    }
  }
  if (best == hostSeat) {
    return false;
  }
  hostSeat = best;
  if (isStarted()) {
    announce("hostChanged", hostSeat, out);
  }
  return true;
}

void Room::removePlayer(int index, std::vector<Outgoing> &out) {
  // seat numbers have to match the game's player order, so everyone behind
  // the removed seat moves up and is told their new number
  seats.erase(seats.begin() + index);
  for (int k = index; k < static_cast<int>(seats.size()); k++) {
    seats[k].index = k;
    if (seats[k].connected && seats[k].peer >= 0) {
      sendJoined(seats[k], out);
    }
  }
  if (hostSeat == index) {
    hostSeat = -1;
  } else if (hostSeat > index) {
    hostSeat--;
  }
}

Json Room::playersJson() const {
  Json list = Json::array();
  for (const Seat &seat : seats) {
    Json entry;
    entry["seat"] = seat.index;
    entry["name"] = seat.name;
    entry["colorIndex"] = seat.colorIndex;
    entry["connected"] = seat.connected;
    entry["isBot"] = seat.isBot;
    entry["left"] = seat.left;
    list.push_back(entry);
  }
  return list;
}

Json Room::lobbyMessage() const {
  Json message;
  message["type"] = MSG_LOBBY;
  message["code"] = code;
  message["hostSeat"] = hostSeat;
  message["players"] = playersJson();
  return message;
}

Json Room::stateMessage(const std::vector<GameEvent> &extraEvents) {
  std::vector<GameEvent> events = pGame->takeEvents();
  for (const GameEvent &event : extraEvents) {
    events.push_back(event);
  }
  Json message;
  message["type"] = MSG_STATE;
  message["code"] = code;
  message["hostSeat"] = hostSeat;
  message["seats"] = playersJson();
  message["view"] = viewToJson(pGame->getView());
  message["events"] = eventsToJson(events);
  return message;
}

void Room::broadcast(const Json &message, std::vector<Outgoing> &out) const {
  // in hot seat one peer owns several seats and should still get one copy
  std::set<int> sent;
  for (const Seat &seat : seats) {
    if (seat.left || !seat.connected || seat.peer < 0 ||
        sent.count(seat.peer) > 0) {
      continue;
    }
    sent.insert(seat.peer);
    out.push_back({seat.peer, message});
  }
}

void Room::sendTo(int peer, const Json &message,
                  std::vector<Outgoing> &out) const {
  out.push_back({peer, message});
}

void Room::sendJoined(const Seat &seat, std::vector<Outgoing> &out) const {
  Json message;
  message["type"] = MSG_ROOM_JOINED;
  message["code"] = code;
  message["seat"] = seat.index;
  message["token"] = seat.token;
  sendTo(seat.peer, message, out);
}

void Room::announce(const std::string &eventType, int seat,
                    std::vector<Outgoing> &out) {
  GameEvent event;
  event.type = eventType;
  event.seat = seat;
  broadcast(stateMessage({event}), out);
}
