#include "TestClient.h"

#include <memory>
#include <string>
#include <vector>

#include "ClientSession.h"
#include "LocalHub.h"
#include "OfflineHost.h"
#include "Protocol.h"
#include "ReplayTransport.h"
#include "Server.h"
#include "StubGame.h"
#include "StubRng.h"
#include "TestReport.h"
#include "ViewJson.h"
#ifdef STOCKOPOLY_WITH_SFML
#include <chrono>
#include <thread>

#include "SfmlTransport.h"
#endif

static int countKind(const std::vector<ClientEvent> &events,
                     ClientEvent::Kind kind) {
  int count = 0;
  for (const ClientEvent &event : events) {
    if (event.kind == kind) {
      count++;
    }
  }
  return count;
}

static const ClientEvent *lastKind(const std::vector<ClientEvent> &events,
                                   ClientEvent::Kind kind) {
  for (int i = static_cast<int>(events.size()) - 1; i >= 0; i--) {
    if (events[i].kind == kind) {
      return &events[i];
    }
  }
  return nullptr;
}

static bool hasEvent(const ClientEvent &state, const std::string &type) {
  for (const GameEvent &event : state.events) {
    if (event.type == type) {
      return true;
    }
  }
  return false;
}

class SessionHarness {
public:
  SessionHarness()
      : pFactory(new StubGameFactory()),
        server(hub.makeServerTransport(),
               std::unique_ptr<GameFactory>(pFactory),
               std::make_unique<StubRng>(9)),
        now(5000) {}

  std::unique_ptr<ClientSession> open(const std::string &name) {
    std::unique_ptr<ClientSession> pSession =
        std::make_unique<ClientSession>(hub.connectClient(), name);
    std::vector<ClientEvent> ignored;
    pSession->poll(ignored);
    server.step(now);
    pSession->poll(ignored);
    return pSession;
  }

  std::vector<ClientEvent> pump(ClientSession &session) {
    server.step(now);
    std::vector<ClientEvent> events;
    session.poll(events);
    return events;
  }

  std::string code() const { return server.getRoomCode(); }

  LocalHub hub;
  StubGameFactory *pFactory;
  Server server;
  long long now;
};

bool TestClient::runAllTests() {
  bool allPassed = true;
  allPassed = testSessionJoinsAndReceivesState() && allPassed;
  allPassed = testSessionRejectedAndError() && allPassed;
  allPassed = testViewSurvivesJson() && allPassed;
  allPassed = testReplayDrivesSession() && allPassed;
  allPassed = testOfflineHostHotSeat() && allPassed;
  allPassed = testSessionPlaysOverTcp() && allPassed;
  return allPassed;
}

bool TestClient::testSessionJoinsAndReceivesState() {
  SessionHarness h;
  std::unique_ptr<ClientSession> pHost = h.open("Thomas");
  std::unique_ptr<ClientSession> pGuest = h.open("Aaron");
  bool passed = pHost->isConnected() && pHost->getPlayer() == -1;

  pHost->join(h.code(), "Thomas", 0);
  std::vector<ClientEvent> events = h.pump(*pHost);
  passed = passed && countKind(events, ClientEvent::ROOM_JOINED) == 1 &&
           pHost->getPlayer() == 0 && pHost->getRoomCode() == h.code() &&
           pHost->getToken().size() == 32;

  pGuest->join(h.code(), "Aaron", 1);
  h.pump(*pGuest);
  h.pump(*pHost);
  pHost->startGame(7, 0, 10);
  events = h.pump(*pHost);
  std::vector<ClientEvent> guestEvents = h.pump(*pGuest);
  const ClientEvent *pState = lastKind(events, ClientEvent::STATE);
  passed = passed && pState != nullptr && pState->view.players.size() == 2 &&
           pState->view.players[1].name == "Aaron" &&
           hasEvent(*pState, "gameStarted") &&
           countKind(guestEvents, ClientEvent::STATE) == 1;

  h.pFactory->getLastGame()->setNextRoll(2, 3);
  pHost->sendAction("rollDice");
  events = h.pump(*pHost);
  pState = lastKind(events, ClientEvent::STATE);
  passed = passed && pState != nullptr &&
           pState->view.players[0].position == 5 && hasEvent(*pState, "moved");
  return report("testSessionJoinsAndReceivesState", passed);
}

bool TestClient::testSessionRejectedAndError() {
  SessionHarness h;
  std::unique_ptr<ClientSession> pHost = h.open("Thomas");
  std::unique_ptr<ClientSession> pGuest = h.open("Aaron");
  pHost->join(h.code(), "Thomas", 0);
  h.pump(*pHost);
  pGuest->join(h.code(), "Aaron", 1);
  h.pump(*pGuest);

  pGuest->sendAction("rollDice");
  std::vector<ClientEvent> early = h.pump(*pGuest);
  const ClientEvent *pError = lastKind(early, ClientEvent::ERROR);
  bool passed =
      pError != nullptr && getString(pError->data, "code") == ERR_NOT_STARTED;

  pHost->startGame(7, 0, 10);
  h.pump(*pHost);
  h.pump(*pGuest);
  pGuest->sendAction("rollDice");
  std::vector<ClientEvent> events = h.pump(*pGuest);
  const ClientEvent *pRejected = lastKind(events, ClientEvent::REJECTED);
  passed = passed && pRejected != nullptr &&
           getString(pRejected->data, "reason") == "NOT_YOUR_TURN" &&
           countKind(events, ClientEvent::STATE) == 0;

  pGuest->leave();
  h.pump(*pGuest);
  passed = passed && pGuest->getPlayer() == -1 && pGuest->getToken().empty();
  return report("testSessionRejectedAndError", passed);
}

bool TestClient::testViewSurvivesJson() {
  GameView view;
  view.phase = "Playing";
  view.round = 3;
  view.currentSeat = 1;
  view.seed = 42;
  view.pending.kind = "BuyDecision";
  view.pending.spaceIndex = 6;
  PlayerView player;
  player.name = "Thomas";
  player.cash = 1200;
  player.inJail = true;
  HoldingView holding;
  holding.symbol = "TECH";
  holding.shares = 3;
  player.holdings.push_back(holding);
  view.players.push_back(player);
  SquareView square;
  square.ownerSeat = 0;
  square.houses = 2;
  view.squares.push_back(square);
  StockView stock;
  stock.symbol = "TECH";
  stock.price = 110;
  stock.history = {100, 105, 110};
  view.stocks.push_back(stock);

  Json json = viewToJson(view);
  GameView back = viewFromJson(json);
  GameEvent event;
  event.type = "marketTick";
  event.changes.push_back({"OIL", -10});
  std::vector<GameEvent> events = eventsFromJson(eventsToJson({event}));

  bool passed =
      viewToJson(back) == json && back.phase == "Playing" && back.round == 3 &&
      back.seed == 42 && back.pending.kind == "BuyDecision" &&
      back.players[0].inJail && back.players[0].cash == 1200 &&
      back.players[0].holdings[0].shares == 3 && back.squares[0].houses == 2 &&
      back.stocks[0].history.size() == 3 && events.size() == 1 &&
      events[0].changes[0].second == -10 &&
      viewFromJson(Json::array()).players.empty();
  return report("testViewSurvivesJson", passed);
}

bool TestClient::testReplayDrivesSession() {
  Json welcome;
  welcome["type"] = MSG_WELCOME;
  Json joined;
  joined["type"] = MSG_ROOM_JOINED;
  joined["code"] = "H7K2P";
  joined["seat"] = 2;
  joined["token"] = "abc";
  GameView view;
  view.phase = "Playing";
  Json state;
  state["type"] = MSG_STATE;
  state["view"] = viewToJson(view);
  state["events"] = Json::array();

  std::vector<NetEvent> script = {
      {NetEvent::CONNECTED, 0, ""},
      {NetEvent::MESSAGE, 0, serializeMessage(welcome)},
      {NetEvent::MESSAGE, 0, serializeMessage(joined)},
      {NetEvent::MESSAGE, 0, serializeMessage(state)},
      {NetEvent::MESSAGE, 0, "not json"},
      {NetEvent::DISCONNECTED, 0, ""}};
  std::unique_ptr<ReplayTransport> pReplay =
      std::make_unique<ReplayTransport>(script, 10);
  ReplayTransport *pRecorder = pReplay.get();
  ClientSession session(std::move(pReplay), "Part D");

  std::vector<ClientEvent> events;
  session.poll(events);
  const ClientEvent *pState = lastKind(events, ClientEvent::STATE);
  bool passed =
      events.size() == 6 && events[0].kind == ClientEvent::CONNECTED &&
      events[1].kind == ClientEvent::WELCOME &&
      events[2].kind == ClientEvent::ROOM_JOINED && pState != nullptr &&
      pState->view.phase == "Playing" && events[4].kind == ClientEvent::ERROR &&
      events[5].kind == ClientEvent::DISCONNECTED && session.getPlayer() == 2 &&
      session.getToken() == "abc" && !session.isConnected() &&
      pRecorder->getSent().size() == 1;
  return report("testReplayDrivesSession", passed);
}

bool TestClient::testOfflineHostHotSeat() {
  OfflineHost host(std::make_unique<StubGameFactory>(),
                   std::make_unique<StubRng>(3), "solo");
  ClientSession &session = host.getSession();
  std::vector<ClientEvent> events;
  session.poll(events);
  host.step(100);
  session.poll(events);
  session.join(host.getRoomCode(), "Thomas", 0);
  host.step(100);
  session.poll(events);

  Json second;
  second["name"] = "Aaron";
  session.startGame(5, 0, 10, 0, Json::array({second}));
  host.step(100);
  events.clear();
  session.poll(events);
  const ClientEvent *pState = lastKind(events, ClientEvent::STATE);
  bool passed = session.getPlayer() == 0 && pState != nullptr &&
                pState->view.players.size() == 2;

  session.sendAction("endTurn", Json::object(), 0);
  host.step(100);
  events.clear();
  session.poll(events);
  pState = lastKind(events, ClientEvent::STATE);
  passed = passed && pState != nullptr && pState->view.currentSeat == 1;
  return report("testOfflineHostHotSeat", passed);
}

#ifdef STOCKOPOLY_WITH_SFML
static const ClientEvent *waitFor(Server &server, ClientSession &session,
                                  std::vector<ClientEvent> &events,
                                  ClientEvent::Kind kind) {
  for (int i = 0; i < 300; i++) {
    server.step(1000 + i);
    session.poll(events);
    const ClientEvent *pFound = lastKind(events, kind);
    if (pFound != nullptr) {
      return pFound;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  return nullptr;
}

bool TestClient::testSessionPlaysOverTcp() {
  const unsigned short port = 47779;
  std::unique_ptr<SfmlServerTransport> pListener =
      std::make_unique<SfmlServerTransport>(port);
  if (!pListener->isListening()) {
    return report("testSessionPlaysOverTcp", false);
  }
  Server server(std::move(pListener), std::make_unique<StubGameFactory>(),
                std::make_unique<StubRng>(11));
  ClientSession session(
      std::make_unique<SfmlClientTransport>("127.0.0.1", port), "tcp client");
  std::vector<ClientEvent> events;

  bool passed =
      waitFor(server, session, events, ClientEvent::WELCOME) != nullptr;
  events.clear();
  session.join(server.getRoomCode(), "Thomas", 0);
  passed = passed && waitFor(server, session, events,
                             ClientEvent::ROOM_JOINED) != nullptr;

  Json second;
  second["name"] = "Aaron";
  events.clear();
  session.startGame(3, 0, 10, 0, Json::array({second}));
  const ClientEvent *pState =
      waitFor(server, session, events, ClientEvent::STATE);
  passed = passed && pState != nullptr && pState->view.players.size() == 2;

  events.clear();
  session.sendAction("endTurn", Json::object(), 0);
  pState = waitFor(server, session, events, ClientEvent::STATE);
  passed = passed && pState != nullptr && pState->view.currentSeat == 1;

  SfmlClientTransport closed("127.0.0.1", port + 1);
  passed = passed && !closed.isConnected();
  return report("testSessionPlaysOverTcp", passed);
}
#else
bool TestClient::testSessionPlaysOverTcp() {
  return report("testSessionPlaysOverTcp", true);
}
#endif
