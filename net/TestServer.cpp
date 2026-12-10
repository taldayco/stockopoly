#include "TestServer.h"

#include <memory>
#include <string>
#include <vector>

#include "../group.h"
#include "LocalHub.h"
#include "Protocol.h"
#include "RulesGame.h"
#include "Server.h"
#include "StubGame.h"
#include "StubRng.h"
#include "TestReport.h"

static Json helloMessage(int version) {
  Json message;
  message["type"] = MSG_HELLO;
  message["protocolVersion"] = version;
  message["clientName"] = "test";
  return message;
}

static Json joinMessage(const std::string &code, const std::string &name,
                        int colorIndex, const std::string &token = "") {
  Json message;
  message["type"] = MSG_JOIN_ROOM;
  message["code"] = code;
  message["playerName"] = name;
  message["colorIndex"] = colorIndex;
  if (!token.empty()) {
    message["token"] = token;
  }
  return message;
}

struct TestPeer {
  std::unique_ptr<Transport> pTransport;
  std::vector<Json> inbox;
  int disconnects = 0;
  int seat = -1;
  std::string token;

  void send(const Json &message) {
    pTransport->send(0, serializeMessage(message));
  }

  void drain() {
    std::vector<NetEvent> events;
    pTransport->poll(events);
    for (const NetEvent &event : events) {
      if (event.kind == NetEvent::DISCONNECTED) {
        disconnects++;
      } else if (event.kind == NetEvent::MESSAGE) {
        std::optional<Json> message = parseMessage(event.payload);
        if (message.has_value()) {
          if (getType(*message) == MSG_ROOM_JOINED) {
            seat = getInt(*message, "seat", -1);
            token = getString(*message, "token");
          }
          inbox.push_back(*message);
        }
      }
    }
  }

  int count(const std::string &type) const {
    int total = 0;
    for (const Json &message : inbox) {
      if (getType(message) == type) {
        total++;
      }
    }
    return total;
  }

  Json last(const std::string &type) const {
    for (int i = static_cast<int>(inbox.size()) - 1; i >= 0; i--) {
      if (getType(inbox[i]) == type) {
        return inbox[i];
      }
    }
    return Json();
  }

  int countEvent(const std::string &eventType) const {
    int total = 0;
    for (const Json &message : inbox) {
      if (getType(message) != MSG_STATE || !message.contains("events")) {
        continue;
      }
      for (const Json &event : message["events"]) {
        if (getString(event, "type") == eventType) {
          total++;
        }
      }
    }
    return total;
  }

  std::string errorCode() const { return getString(last(MSG_ERROR), "code"); }
  std::string rejectReason() const {
    return getString(last(MSG_REJECTED), "reason");
  }
  void clear() { inbox.clear(); }
};

class Harness {
public:
  explicit Harness(std::unique_ptr<GameFactory> newFactory = nullptr)
      : pFactory(newFactory ? nullptr : new StubGameFactory()),
        server(hub.makeServerTransport(),
               newFactory ? std::move(newFactory)
                          : std::unique_ptr<GameFactory>(pFactory),
               std::make_unique<StubRng>(7)),
        now(1000000) {}

  std::string code() const { return server.getRoomCode(); }

  void step(long long advanceMs = 0) {
    now += advanceMs;
    server.step(now);
  }

  TestPeer connect() {
    TestPeer client;
    client.pTransport = hub.connectClient();
    step();
    client.drain();
    client.clear();
    return client;
  }

  TestPeer greeted() {
    TestPeer client = connect();
    client.send(helloMessage(PROTOCOL_VERSION));
    step();
    client.drain();
    client.clear();
    return client;
  }

  TestPeer joined(const std::string &name, int colorIndex = 0) {
    TestPeer client = greeted();
    client.send(joinMessage(code(), name, colorIndex));
    step();
    client.drain();
    client.clear();
    return client;
  }

  void startGame(TestPeer &host, const Json &extra = Json::object()) {
    Json message;
    message["type"] = MSG_START_GAME;
    message["seed"] = 7;
    for (auto it = extra.begin(); it != extra.end(); ++it) {
      message[it.key()] = it.value();
    }
    host.send(message);
    step();
  }

  void act(TestPeer &client, const std::string &name,
           const Json &args = Json::object(), int seat = -1) {
    Json message;
    message["type"] = MSG_ACTION;
    message["name"] = name;
    message["args"] = args;
    if (seat >= 0) {
      message["seat"] = seat;
    }
    client.send(message);
    step();
  }

  StubGame *game() { return pFactory->getLastGame(); }

  LocalHub hub;
  StubGameFactory *pFactory;
  Server server;
  long long now;
};

bool TestServer::runAllTests() {
  bool allPassed = true;
  allPassed = testHelloAndVersion() && allPassed;
  allPassed = testJoinLobbyAndFullRoom() && allPassed;
  allPassed = testStartBroadcastsState() && allPassed;
  allPassed = testActionsBroadcastOrReject() && allPassed;
  allPassed = testMarketOpenBurstTicks() && allPassed;
  allPassed = testDisconnectRejoinAndHandoff() && allPassed;
  allPassed = testLeaveReindexesBeforeStart() && allPassed;
  allPassed = testRoundLimitEndsGame() && allPassed;
  allPassed = testHotSeatAndBots() && allPassed;
  allPassed = testRulesThroughServer() && allPassed;
  allPassed = testAuctionAndTrade() && allPassed;
  allPassed = testMortgage() && allPassed;
  allPassed = testRentAndHouses() && allPassed;
  allPassed = testRailAndUtilityRent() && allPassed;
  allPassed = testThreeDoublesGoToJail() && allPassed;
  allPassed = testCardText() && allPassed;
  return allPassed;
}

bool TestServer::testHelloAndVersion() {
  Harness h;
  TestPeer early = h.connect();
  early.send(joinMessage(h.code(), "Early", 0));
  h.step();
  early.drain();
  bool passed = early.errorCode() == ERR_NEED_HELLO;

  TestPeer old = h.connect();
  old.send(helloMessage(99));
  h.step();
  old.drain();
  passed =
      passed && old.errorCode() == ERR_VERSION_MISMATCH && old.disconnects == 1;

  TestPeer fresh = h.connect();
  fresh.send(helloMessage(PROTOCOL_VERSION));
  h.step();
  fresh.drain();
  passed =
      passed && fresh.count(MSG_WELCOME) == 1 &&
      getInt(fresh.last(MSG_WELCOME), "protocolVersion") == PROTOCOL_VERSION;

  fresh.clear();
  fresh.pTransport->send(0, "this is not json");
  h.step();
  fresh.drain();
  passed =
      passed && fresh.errorCode() == ERR_BAD_MESSAGE && fresh.disconnects == 0;
  return report("testHelloAndVersion", passed);
}

bool TestServer::testJoinLobbyAndFullRoom() {
  Harness h;
  TestPeer a = h.greeted();
  a.send(joinMessage("ZZZZZ", "Lost", 0));
  h.step();
  a.drain();
  bool passed = a.errorCode() == ERR_WRONG_CODE;

  a.clear();
  a.send(joinMessage(h.code(), "Thomas", 2));
  h.step();
  a.drain();
  Json lobby = a.last(MSG_LOBBY);
  passed = passed && a.seat == 0 && a.token.size() == 32 &&
           getInt(lobby, "hostSeat") == 0 && lobby["players"].size() == 1 &&
           getString(lobby["players"][0], "name") == "Thomas";

  TestPeer b = h.greeted();
  a.clear();
  b.send(joinMessage(h.code(), "Aaron", 1));
  h.step();
  a.drain();
  b.drain();
  passed = passed && b.seat == 1 && a.last(MSG_LOBBY)["players"].size() == 2 &&
           getInt(b.last(MSG_LOBBY)["players"][1], "colorIndex") == 1;

  TestPeer c = h.joined("C");
  TestPeer d = h.joined("D");
  TestPeer e = h.greeted();
  e.send(joinMessage(h.code(), "E", 0));
  h.step();
  e.drain();
  passed = passed && e.errorCode() == ERR_ROOM_FULL &&
           h.server.getRoom().countActive() == 4;
  return report("testJoinLobbyAndFullRoom", passed);
}

bool TestServer::testStartBroadcastsState() {
  Harness h;
  TestPeer a = h.joined("A");
  h.startGame(a);
  a.drain();
  bool passed = a.errorCode() == ERR_TOO_FEW_PLAYERS;

  TestPeer b = h.joined("B");
  h.startGame(b);
  b.drain();
  passed = passed && b.errorCode() == ERR_NOT_HOST;

  a.clear();
  b.clear();
  h.startGame(a);
  a.drain();
  b.drain();
  Json state = a.last(MSG_STATE);
  passed = passed && a.count(MSG_STATE) == 1 && b.count(MSG_STATE) == 1 &&
           state["view"]["players"].size() == 2 &&
           getString(state["view"], "phase") == "Playing" &&
           a.countEvent("gameStarted") == 1;

  a.clear();
  h.startGame(a);
  a.drain();
  TestPeer c = h.greeted();
  c.send(joinMessage(h.code(), "C", 0));
  h.step();
  c.drain();
  passed = passed && a.errorCode() == ERR_ALREADY_STARTED &&
           c.errorCode() == ERR_ALREADY_STARTED;
  return report("testStartBroadcastsState", passed);
}

bool TestServer::testActionsBroadcastOrReject() {
  Harness h;
  TestPeer a = h.joined("A");
  h.act(a, "rollDice");
  a.drain();
  bool passed = a.errorCode() == ERR_NOT_STARTED;

  TestPeer b = h.joined("B");
  h.startGame(a);
  a.drain();
  b.drain();
  a.clear();
  b.clear();
  h.act(b, "rollDice");
  a.drain();
  b.drain();
  passed = passed && b.rejectReason() == "NOT_YOUR_TURN" && a.inbox.empty();

  h.act(b, "rollDice", Json::object(), 0);
  b.drain();
  passed = passed && b.errorCode() == ERR_NOT_YOUR_SEAT;

  a.clear();
  b.clear();
  h.game()->setNextRoll(3, 4);
  h.act(a, "rollDice");
  a.drain();
  b.drain();
  Json state = a.last(MSG_STATE);
  passed = passed && a.count(MSG_STATE) == 1 && b.count(MSG_STATE) == 1 &&
           state["view"] == b.last(MSG_STATE)["view"] &&
           getInt(state["view"]["players"][0], "position") == 7 &&
           a.countEvent("rolled") == 1 && b.countEvent("moved") == 1;
  return report("testActionsBroadcastOrReject", passed);
}

bool TestServer::testMarketOpenBurstTicks() {
  Harness h;
  TestPeer a = h.joined("A");
  TestPeer b = h.joined("B");
  Json extra;
  extra["marketOpenTicks"] = 3;
  h.startGame(a, extra);
  a.drain();
  b.drain();
  a.clear();
  h.game()->setNextRoll(1, 3);
  h.act(a, "rollDice");
  a.drain();
  Json pending = a.last(MSG_STATE)["view"]["pending"];
  bool passed = getString(pending, "kind") == "MarketOpenBurst" &&
                getInt(pending, "ticksRemaining") == 3;

  a.clear();
  h.step(100);
  a.drain();
  passed = passed && a.count(MSG_STATE) == 0;
  h.step(200);
  h.step(300);
  h.step(300);
  a.drain();
  b.drain();
  passed = passed && a.countEvent("marketTick") == 3 &&
           b.countEvent("marketTick") == 3 &&
           a.countEvent("marketOpenEnd") == 1 &&
           getString(a.last(MSG_STATE)["view"]["pending"], "kind") == "None";
  return report("testMarketOpenBurstTicks", passed);
}

bool TestServer::testDisconnectRejoinAndHandoff() {
  Harness h;
  TestPeer a = h.joined("A");
  TestPeer b = h.joined("B", 1);
  h.startGame(a);
  a.drain();
  b.drain();
  a.clear();
  std::string token = b.token;
  b.pTransport.reset();
  h.step();
  a.drain();
  bool passed = a.countEvent("playerDisconnected") == 1 &&
                !getBool(a.last(MSG_STATE)["seats"][1], "connected");

  TestPeer c = h.greeted();
  c.send(joinMessage(h.code(), "B", 1, "0000000000000000"));
  h.step();
  c.drain();
  passed = passed && c.errorCode() == ERR_BAD_TOKEN;
  c.clear();
  a.clear();
  c.send(joinMessage(h.code(), "B", 1, token));
  h.step();
  a.drain();
  c.drain();
  passed = passed && c.seat == 1 && c.count(MSG_STATE) == 1 &&
           a.countEvent("playerConnected") == 1;

  a.pTransport.reset();
  h.step();
  c.clear();
  h.step(HOST_HANDOFF_MS - 1000);
  c.drain();
  passed = passed && c.countEvent("hostChanged") == 0;
  h.step(2000);
  c.drain();
  passed = passed && c.countEvent("hostChanged") == 1 &&
           h.server.getRoom().getHostSeat() == 1;
  return report("testDisconnectRejoinAndHandoff", passed);
}

bool TestServer::testLeaveReindexesBeforeStart() {
  Harness h;
  TestPeer a = h.joined("A");
  TestPeer b = h.joined("B");
  TestPeer c = h.joined("C");
  Json leave;
  leave["type"] = MSG_LEAVE_ROOM;
  b.send(leave);
  h.step();
  a.drain();
  c.drain();
  bool passed = c.seat == 1 && a.last(MSG_LOBBY)["players"].size() == 2 &&
                getString(a.last(MSG_LOBBY)["players"][1], "name") == "C";
  c.clear();
  a.send(leave);
  h.step();
  c.drain();
  passed = passed && c.seat == 0 &&
           getInt(c.last(MSG_LOBBY), "hostSeat") == 0 &&
           h.server.getRoom().countActive() == 1;
  return report("testLeaveReindexesBeforeStart", passed);
}

bool TestServer::testRoundLimitEndsGame() {
  Harness h;
  TestPeer a = h.joined("A");
  TestPeer b = h.joined("B");
  Json extra;
  extra["roundLimit"] = 1;
  h.startGame(a, extra);
  h.act(a, "endTurn");
  h.act(b, "endTurn");
  a.drain();
  b.drain();
  bool passed = getString(a.last(MSG_STATE)["view"], "phase") == "GameOver" &&
                b.countEvent("gameOver") == 1;
  a.clear();
  h.act(a, "rollDice");
  a.drain();
  passed = passed && a.rejectReason() == "GAME_OVER";
  return report("testRoundLimitEndsGame", passed);
}

bool TestServer::testHotSeatAndBots() {
  Harness h;
  TestPeer a = h.joined("A");
  Json extra;
  Json second;
  second["name"] = "P2";
  extra["localPlayers"] = Json::array({second});
  extra["fillWithBots"] = 1;
  h.startGame(a, extra);
  a.drain();
  Json state = a.last(MSG_STATE);
  bool passed = state["view"]["players"].size() == 3 &&
                getString(state["view"]["players"][1], "name") == "P2" &&
                getBool(state["seats"][2], "isBot");

  a.clear();
  h.act(a, "endTurn", Json::object(), 1);
  a.drain();
  passed = passed && a.rejectReason() == "NOT_YOUR_TURN";
  a.clear();
  h.act(a, "endTurn", Json::object(), 0);
  a.drain();
  passed = passed && getInt(a.last(MSG_STATE)["view"], "currentSeat") == 1;
  a.clear();
  h.act(a, "endTurn", Json::object(), 1);
  a.drain();
  passed = passed && getInt(a.last(MSG_STATE)["view"], "currentSeat") == 2;
  return report("testHotSeatAndBots", passed);
}

bool TestServer::testRulesThroughServer() {
  Harness h(std::make_unique<RulesGameFactory>());
  TestPeer a = h.joined("Thomas");
  TestPeer b = h.joined("Aaron", 1);
  h.startGame(a);
  a.drain();
  b.drain();
  Json view = a.last(MSG_STATE)["view"];
  bool passed = view["players"].size() == 2 && view["squares"].size() == 40 &&
                view["stocks"].size() == 4 &&
                getInt(view["players"][0], "cash") == 1500 &&
                getInt(view, "currentSeat") == 0;

  a.clear();
  h.act(b, "rollDice");
  b.drain();
  passed = passed && b.rejectReason() == "NOT_YOUR_TURN";

  for (int turnRolls = 0; turnRolls < 4; turnRolls++) {
    h.act(a, "rollDice");
    a.drain();
    view = a.last(MSG_STATE)["view"];
    passed = passed && a.countEvent("rolled") == turnRolls + 1;
    if (getString(view["pending"], "kind") == "BuyDecision") {
      int spot = getInt(view["pending"], "spaceIndex");
      int cashBefore = getInt(view["players"][0], "cash");
      h.act(a, "buyProperty");
      a.drain();
      view = a.last(MSG_STATE)["view"];
      passed = passed && getInt(view["squares"][spot], "ownerSeat") == 0 &&
               getInt(view["players"][0], "cash") < cashBefore;
    }
    bool doubles = getInt(view, "d1") == getInt(view, "d2");
    bool inJail = getBool(view["players"][0], "inJail");
    if (!doubles || inJail) {
      break;
    }
  }
  h.act(a, "endTurn");
  a.drain();
  b.drain();
  view = b.last(MSG_STATE)["view"];
  passed = passed && getInt(view, "currentSeat") == 1 &&
           b.countEvent("turnStart") >= 1;

  int price = 0;
  for (const Json &stock : view["stocks"]) {
    if (getString(stock, "symbol") == "TECH") {
      price = getInt(stock, "price");
    }
  }
  Json args;
  args["symbol"] = "TECH";
  args["quantity"] = 2;
  b.clear();
  h.act(b, "buyStock", args);
  b.drain();
  view = b.last(MSG_STATE)["view"];
  passed = passed && price > 0 && b.countEvent("stockTrade") == 1 &&
           getInt(view["players"][1], "cash") == 1500 - 2 * price &&
           view["players"][1]["holdings"].size() == 1 &&
           getInt(view["players"][1]["holdings"][0], "shares") == 2;

  h.act(a, "rollDice");
  a.drain();
  passed = passed && a.rejectReason() == "NOT_YOUR_TURN";
  return report("testRulesThroughServer", passed);
}

bool TestServer::testAuctionAndTrade() {
  Spaces spaces;
  Deck deck;
  Group group(&spaces, &deck, 2);

  bool passed = group.rollDice(1, 2) && group.purchasePending &&
                group.pendingProperty.spotID == 3 && !group.endTurn();
  passed = passed && group.declineBuy() && group.auctionPending &&
           group.auctionSpot == 3 && group.auctionTurn == 1 &&
           !group.auctionBid(0);
  passed = passed && group.auctionBid(1) && group.auctionBid(0) &&
           group.auctionBidAmount == 20 && group.auctionPullOut(1);
  passed = passed && !group.auctionPending && group.getSpace(3).owner == 0 &&
           group.getPlayer(0).money == 1480 && group.endTurn();

  passed = passed && group.rollDice(2, 4) && group.confirmBuy() &&
           group.getSpace(6).owner == 1 && group.endTurn();

  passed = passed && !group.proposeTrade(1, 6, -1, 0) &&
           !group.proposeTrade(1, -1, -1, 50) &&
           group.proposeTrade(1, 3, 6, 100) && group.tradePending &&
           !group.acceptTrade(0) && !group.rollDice(1, 1);
  int moneyBefore = group.getPlayer(1).money;
  passed = passed && group.acceptTrade(1) && !group.tradePending &&
           group.getSpace(3).owner == 1 && group.getSpace(6).owner == 0 &&
           group.getPlayer(0).money == 1380 &&
           group.getPlayer(1).money == moneyBefore + 100;

  passed = passed && group.proposeTrade(1, 6, -1, -50) &&
           group.rejectTrade(1) && group.getSpace(6).owner == 0;
  return report("testAuctionAndTrade", passed);
}

bool TestServer::testMortgage() {
  Spaces spaces;
  Deck deck;
  Group group(&spaces, &deck, 2);
  int value = group.getSpace(3).cost / 2;

  bool passed = group.rollDice(1, 2) && group.confirmBuy() &&
                !group.mortgageProperty(6) && !group.unmortgageProperty(3);
  int cashBefore = group.getPlayer(0).money;
  passed = passed && group.mortgageProperty(3) &&
           group.getSpace(3).isMortgaged && group.getSpace(3).owner == 0 &&
           group.getPlayer(0).money == cashBefore + value &&
           !group.mortgageProperty(3) && !group.buildHouse(3) &&
           group.endTurn();

  cashBefore = group.getPlayer(0).money;
  passed = passed && group.rollDice(1, 2) && group.getPlayer(1).money == 1500 &&
           group.getPlayer(0).money == cashBefore && group.endTurn();

  passed = passed && group.unmortgageProperty(3) &&
           !group.getSpace(3).isMortgaged &&
           group.getPlayer(0).money == cashBefore - value;

  passed = passed && group.mortgageProperty(3) &&
           group.proposeTrade(1, 3, -1, 0) && group.acceptTrade(1) &&
           group.getSpace(3).owner == 1 && group.getSpace(3).isMortgaged;
  return report("testMortgage", passed);
}

bool TestServer::testRentAndHouses() {
  Spaces spaces;
  Deck deck;
  Group group(&spaces, &deck, 2);

  bool passed = group.rollDice(6, 5) && group.confirmBuy() && group.endTurn();
  int ownerBefore = group.getPlayer(0).money;
  passed =
      passed && group.rollDice(6, 5) &&
      group.getPlayer(1).money == 1500 - group.getSpace(11).baseRent &&
      group.getPlayer(0).money == ownerBefore + group.getSpace(11).baseRent &&
      group.endTurn();
  for (int i = 0; i < 4; i++) {
    passed = passed && group.rollDice(6, 5) && group.endTurn();
  }

  passed = passed && group.rollDice(1, 3) && group.confirmBuy() &&
           !group.buildHouse(37) && group.endTurn();
  int renterBefore = group.getPlayer(1).money;
  passed =
      passed && group.rollDice(1, 3) &&
      group.getPlayer(1).money == renterBefore - group.getSpace(37).baseRent &&
      group.endTurn();

  passed = passed && group.rollDice(1, 1) && group.confirmBuy();
  ownerBefore = group.getPlayer(0).money;
  passed =
      passed && group.buildHouse(37) && group.getSpace(37).timesBuilt == 1 &&
      group.getPlayer(0).money == ownerBefore - group.getSpace(37).buildCost &&
      !group.mortgageProperty(37) && !group.buildHouse(37) &&
      !group.mortgageProperty(39) && !group.proposeTrade(1, 39, -1, 0) &&
      group.rollDice(1, 2) && group.endTurn();

  renterBefore = group.getPlayer(1).money;
  passed = passed && group.rollDice(1, 1) &&
           group.getPlayer(1).money ==
               renterBefore - group.getSpace(39).baseRent * 2;
  renterBefore = group.getPlayer(1).money;
  group.payRent(group.getSpace(37));
  passed = passed &&
           group.getPlayer(1).money ==
               renterBefore - group.getSpace(37).rentW1House &&
           group.rollDice(1, 2) && group.endTurn();

  ownerBefore = group.getPlayer(0).money;
  passed = passed && group.sellHouse(37) &&
           group.getSpace(37).timesBuilt == 0 &&
           group.getPlayer(0).money ==
               ownerBefore + group.getSpace(37).buildCost / 2 &&
           !group.sellHouse(37);
  passed = passed && group.mortgageProperty(39) && !group.buildHouse(37);
  return report("testRentAndHouses", passed);
}

bool TestServer::testRailAndUtilityRent() {
  Spaces spaces;
  Deck deck;
  Group group(&spaces, &deck, 2);

  bool passed = group.rollDice(1, 4) && group.confirmBuy() && group.endTurn();
  passed = passed && group.rollDice(1, 4) && group.getPlayer(1).money == 1475 &&
           group.endTurn();
  passed =
      passed && group.rollDice(3, 4) && group.confirmBuy() && group.endTurn();
  int ownerBefore = group.getPlayer(0).money;
  passed = passed && group.rollDice(3, 4) &&
           group.getPlayer(1).money == 1475 - 4 * 7 &&
           group.getPlayer(0).money == ownerBefore + 4 * 7;
  return report("testRailAndUtilityRent", passed);
}

bool TestServer::testThreeDoublesGoToJail() {
  Spaces spaces;
  Deck deck;
  Group group(&spaces, &deck, 2);

  bool passed = group.rollDice(1, 1) && group.rollDice(1, 1) &&
                group.getPlayer(0).space == 4 && !group.endTurn();
  passed = passed && group.rollDice(1, 1) && group.getPlayer(0).space == 10 &&
           group.getPlayer(0).inJail == 3 && !group.purchasePending &&
           !group.rollDice(1, 2) && group.endTurn() &&
           group.getCurrentPlayer() == 1;
  return report("testThreeDoublesGoToJail", passed);
}

bool TestServer::testCardText() {
  Spaces spaces;
  Deck deck;
  Group group(&spaces, &deck, 2);

  bool passed = group.lastCard.empty() && group.rollDice(1, 1) &&
                group.lastCard.find("Community Chest: ") == 0 &&
                group.lastCard.size() > 17;
  passed = passed && group.rollDice(1, 2) && group.lastCard.empty();
  return report("testCardText", passed);
}
