#include "ClientSession.h"

#include "Protocol.h"
#include "ViewJson.h"

ClientSession::ClientSession(std::unique_ptr<Transport> newTransport,
                             const std::string &newClientName)
    : pTransport(std::move(newTransport)), clientName(newClientName),
      connected(false), seat(-1) {}

void ClientSession::join(const std::string &code, const std::string &name,
                         int colorIndex, const std::string &rejoinToken) {
  Json message;
  message["type"] = MSG_JOIN_ROOM;
  message["code"] = code;
  message["playerName"] = name;
  message["colorIndex"] = colorIndex;
  if (!rejoinToken.empty()) {
    message["token"] = rejoinToken;
  }
  sendJson(message);
}

void ClientSession::startGame(unsigned seed, int roundLimit,
                              int marketOpenTicks, int fillWithBots,
                              const Json &localPlayers) {
  Json message;
  message["type"] = MSG_START_GAME;
  message["seed"] = seed;
  message["roundLimit"] = roundLimit;
  message["marketOpenTicks"] = marketOpenTicks;
  message["fillWithBots"] = fillWithBots;
  message["localPlayers"] = localPlayers;
  sendJson(message);
}

void ClientSession::sendAction(const std::string &name, const Json &args,
                               int actingPlayer) {
  Json message;
  message["type"] = MSG_ACTION;
  message["name"] = name;
  message["args"] = args;
  if (actingPlayer >= 0) {
    message["seat"] = actingPlayer;
  }
  sendJson(message);
}

void ClientSession::leave() {
  Json message;
  message["type"] = MSG_LEAVE_ROOM;
  sendJson(message);
  seat = -1;
  roomCode.clear();
  token.clear();
}

void ClientSession::poll(std::vector<ClientEvent> &events) {
  std::vector<NetEvent> netEvents;
  pTransport->poll(netEvents);
  for (const NetEvent &netEvent : netEvents) {
    ClientEvent event;
    if (netEvent.kind == NetEvent::CONNECTED) {
      connected = true;
      // the server ignores everything until it gets a hello
      Json hello;
      hello["type"] = MSG_HELLO;
      hello["protocolVersion"] = PROTOCOL_VERSION;
      hello["clientName"] = clientName;
      sendJson(hello);
      event.kind = ClientEvent::CONNECTED;
      events.push_back(event);
    } else if (netEvent.kind == NetEvent::DISCONNECTED) {
      connected = false;
      event.kind = ClientEvent::DISCONNECTED;
      events.push_back(event);
    } else {
      std::optional<Json> message = parseMessage(netEvent.payload);
      if (!message.has_value()) {
        event.kind = ClientEvent::ERROR;
        event.data =
            makeError(ERR_BAD_MESSAGE, "unreadable message from server");
        events.push_back(event);
      } else {
        events.push_back(translate(*message));
      }
    }
  }
}

ClientEvent ClientSession::translate(const Json &message) {
  ClientEvent event;
  event.data = message;
  std::string type = getType(message);
  if (type == MSG_WELCOME) {
    event.kind = ClientEvent::WELCOME;
  } else if (type == MSG_ROOM_JOINED) {
    event.kind = ClientEvent::ROOM_JOINED;
    seat = getInt(message, "seat", -1);
    roomCode = getString(message, "code");
    token = getString(message, "token");
  } else if (type == MSG_LOBBY) {
    event.kind = ClientEvent::LOBBY;
  } else if (type == MSG_STATE) {
    event.kind = ClientEvent::STATE;
    if (message.contains("view")) {
      event.view = viewFromJson(message["view"]);
    }
    if (message.contains("events")) {
      event.events = eventsFromJson(message["events"]);
    }
  } else if (type == MSG_REJECTED) {
    event.kind = ClientEvent::REJECTED;
  } else if (type == MSG_ERROR) {
    event.kind = ClientEvent::ERROR;
  } else if (type == MSG_ROOM_CLOSED) {
    event.kind = ClientEvent::ROOM_CLOSED;
    seat = -1;
    roomCode.clear();
    token.clear();
  }
  return event;
}

bool ClientSession::isConnected() const { return connected; }

int ClientSession::getPlayer() const { return seat; }

std::string ClientSession::getRoomCode() const { return roomCode; }

std::string ClientSession::getToken() const { return token; }

void ClientSession::sendJson(const Json &message) {
  pTransport->send(0, serializeMessage(message));
}
