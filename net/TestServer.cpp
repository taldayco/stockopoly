#include "TestServer.h"

#include <memory>
#include <string>
#include <vector>

#include "LocalHub.h"
#include "Protocol.h"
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

struct TestClient {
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
  Harness()
      : pFactory(new StubGameFactory()),
        server(hub.makeServerTransport(),
               std::unique_ptr<GameFactory>(pFactory),
               std::make_unique<StubRng>(7)),
        now(1000000) {}

  std::string code() const { return server.getRoomCode(); }

  void step(long long advanceMs = 0) {
    now += advanceMs;
    server.step(now);
  }

  TestClient connect() {
    TestClient client;
    client.pTransport = hub.connectClient();
    step();
    client.drain();
    client.clear();
    return client;
  }

  TestClient greeted() {
    TestClient client = connect();
    client.send(helloMessage(PROTOCOL_VERSION));
    step();
    client.drain();
    client.clear();
    return client;
  }

  TestClient joined(const std::string &name, int colorIndex = 0) {
    TestClient client = greeted();
    client.send(joinMessage(code(), name, colorIndex));
    step();
    client.drain();
    client.clear();
    return client;
  }

  void startGame(TestClient &host, const Json &extra = Json::object()) {
    Json message;
    message["type"] = MSG_START_GAME;
    message["seed"] = 7;
    for (auto it = extra.begin(); it != extra.end(); ++it) {
      message[it.key()] = it.value();
    }
    host.send(message);
    step();
  }

  void act(TestClient &client, const std::string &name,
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
  return allPassed;
}

bool TestServer::testHelloAndVersion() {
  Harness h;
  TestClient early = h.connect();
  early.send(joinMessage(h.code(), "Early", 0));
  h.step();
  early.drain();
  bool passed = early.errorCode() == ERR_NEED_HELLO;

  TestClient old = h.connect();
  old.send(helloMessage(99));
  h.step();
  old.drain();
  passed =
      passed && old.errorCode() == ERR_VERSION_MISMATCH && old.disconnects == 1;

  TestClient fresh = h.connect();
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
  TestClient a = h.greeted();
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

  TestClient b = h.greeted();
  a.clear();
  b.send(joinMessage(h.code(), "Aaron", 1));
  h.step();
  a.drain();
  b.drain();
  passed = passed && b.seat == 1 && a.last(MSG_LOBBY)["players"].size() == 2 &&
           getInt(b.last(MSG_LOBBY)["players"][1], "colorIndex") == 1;

  TestClient c = h.joined("C");
  TestClient d = h.joined("D");
  TestClient e = h.greeted();
  e.send(joinMessage(h.code(), "E", 0));
  h.step();
  e.drain();
  passed = passed && e.errorCode() == ERR_ROOM_FULL &&
           h.server.getRoom().countActive() == 4;
  return report("testJoinLobbyAndFullRoom", passed);
}

bool TestServer::testStartBroadcastsState() {
  Harness h;
  TestClient a = h.joined("A");
  h.startGame(a);
  a.drain();
  bool passed = a.errorCode() == ERR_TOO_FEW_PLAYERS;

  TestClient b = h.joined("B");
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
  TestClient c = h.greeted();
  c.send(joinMessage(h.code(), "C", 0));
  h.step();
  c.drain();
  passed = passed && a.errorCode() == ERR_ALREADY_STARTED &&
           c.errorCode() == ERR_ALREADY_STARTED;
  return report("testStartBroadcastsState", passed);
}

bool TestServer::testActionsBroadcastOrReject() {
  Harness h;
  TestClient a = h.joined("A");
  h.act(a, "rollDice");
  a.drain();
  bool passed = a.errorCode() == ERR_NOT_STARTED;

  TestClient b = h.joined("B");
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
  TestClient a = h.joined("A");
  TestClient b = h.joined("B");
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
  TestClient a = h.joined("A");
  TestClient b = h.joined("B", 1);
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

  TestClient c = h.greeted();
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
  TestClient a = h.joined("A");
  TestClient b = h.joined("B");
  TestClient c = h.joined("C");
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
  TestClient a = h.joined("A");
  TestClient b = h.joined("B");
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
  TestClient a = h.joined("A");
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
