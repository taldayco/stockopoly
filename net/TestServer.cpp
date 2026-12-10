#include "TestServer.h"

#include <memory>
#include <string>
#include <vector>

#include "../group.h"
#include "LocalHub.h"
#include "Protocol.h"
#include "RulesGame.h"
#include "Server.h"
#include "StubRng.h"
#include "TestReport.h"

struct TestPeer {
  std::unique_ptr<Transport> pTransport;
  std::vector<Json> inbox;

  void send(const Json &message) {
    pTransport->send(0, serializeMessage(message));
  }

  void drain() {
    std::vector<NetEvent> events;
    pTransport->poll(events);
    for (const NetEvent &event : events) {
      if (event.kind == NetEvent::MESSAGE) {
        std::optional<Json> message = parseMessage(event.payload);
        if (message.has_value()) {
          inbox.push_back(*message);
        }
      }
    }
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

  std::string rejectReason() const {
    return getString(last(MSG_REJECTED), "reason");
  }
  void clear() { inbox.clear(); }
};

// a server with the rules game and helpers to join players and send actions
class Harness {
public:
  Harness()
      : server(hub.makeServerTransport(), std::make_unique<RulesGameFactory>(),
               std::make_unique<StubRng>(7)),
        now(1000000) {}

  void step(long long advanceMs = 0) {
    now += advanceMs;
    server.step(now);
  }

  TestPeer joined(const std::string &name) {
    TestPeer client;
    client.pTransport = hub.connectClient();
    step();
    Json hello;
    hello["type"] = MSG_HELLO;
    hello["protocolVersion"] = PROTOCOL_VERSION;
    hello["clientName"] = "test";
    client.send(hello);
    step();
    Json join;
    join["type"] = MSG_JOIN_ROOM;
    join["code"] = server.getRoomCode();
    join["playerName"] = name;
    client.send(join);
    step();
    client.drain();
    client.clear();
    return client;
  }

  void startGame(TestPeer &host) {
    Json message;
    message["type"] = MSG_START_GAME;
    host.send(message);
    step();
  }

  void act(TestPeer &client, const std::string &name,
           const Json &args = Json::object()) {
    Json message;
    message["type"] = MSG_ACTION;
    message["name"] = name;
    message["args"] = args;
    client.send(message);
    step();
  }

  LocalHub hub;
  Server server;
  long long now;
};

bool TestServer::runAllTests() {
  bool allPassed = true;
  allPassed = testRulesThroughServer() && allPassed;
  allPassed = testRentAndHouses() && allPassed;
  return allPassed;
}

bool TestServer::testRulesThroughServer() {
  Harness h;
  TestPeer a = h.joined("Thomas");
  TestPeer b = h.joined("Aaron");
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
    // doubles onto free parking starts a market burst that blocks the next
    // roll, so any burst is waited out first
    for (int tick = 0; tick < 20; tick++) {
      h.step(300);
    }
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

bool TestServer::testRentAndHouses() {
  Spaces spaces;
  Deck deck;
  Group group(&spaces, &deck, 2);

  // fixed dice walk player 1 to park place and boardwalk. card squares on the
  // way change cash at random, so only differences around each event are
  // checked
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
  // player 2 never lands on the square with the house, so rent is charged
  // directly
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
