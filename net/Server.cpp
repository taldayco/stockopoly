#include "Server.h"

#include "Protocol.h"
#include "RoomCode.h"

Server::Server(std::unique_ptr<Transport> newTransport,
               std::unique_ptr<GameFactory> newFactory,
               std::unique_ptr<Rng> newRng)
    // room is declared after the factory and rng because it keeps references
    // to both
    : pTransport(std::move(newTransport)), pFactory(std::move(newFactory)),
      pRng(std::move(newRng)), room(makeRoomCode(*pRng), *pFactory, *pRng) {}

void Server::step(long long nowMs) {
  std::vector<NetEvent> events;
  pTransport->poll(events);
  std::vector<Outgoing> out;
  for (const NetEvent &event : events) {
    handleEvent(event, nowMs, out);
  }
  room.tick(nowMs, out);
  flush(out);
  for (int peer : dropAfterFlush) {
    pTransport->disconnect(peer);
    auto it = peers.find(peer);
    if (it != peers.end()) {
      if (it->second.inRoom) {
        std::vector<Outgoing> late;
        room.onDisconnect(peer, nowMs, late);
        flush(late);
      }
      peers.erase(it);
    }
  }
  dropAfterFlush.clear();
}

std::string Server::getRoomCode() const { return room.getCode(); }

const Room &Server::getRoom() const { return room; }

int Server::countPeers() const { return static_cast<int>(peers.size()); }

void Server::handleEvent(const NetEvent &event, long long nowMs,
                         std::vector<Outgoing> &out) {
  if (event.kind == NetEvent::CONNECTED) {
    peers[event.peer] = PeerInfo();
    return;
  }
  if (event.kind == NetEvent::DISCONNECTED) {
    auto it = peers.find(event.peer);
    if (it != peers.end()) {
      if (it->second.inRoom) {
        room.onDisconnect(event.peer, nowMs, out);
      }
      peers.erase(it);
    }
    return;
  }
  std::optional<Json> message = parseMessage(event.payload);
  if (!message.has_value()) {
    out.push_back({event.peer,
                   makeError(ERR_BAD_MESSAGE, "could not read that message")});
    return;
  }
  handleMessage(event.peer, *message, nowMs, out);
}

void Server::handleMessage(int peer, const Json &message, long long nowMs,
                           std::vector<Outgoing> &out) {
  PeerInfo &info = peers[peer];
  std::string type = getType(message);

  if (type == MSG_HELLO) {
    if (getInt(message, "protocolVersion", -1) != PROTOCOL_VERSION) {
      out.push_back({peer, makeError(ERR_VERSION_MISMATCH,
                                     "update your client to version " +
                                         std::to_string(PROTOCOL_VERSION))});
      // dropped after the flush so the error reaches them first
      dropAfterFlush.push_back(peer);
      return;
    }
    info.greeted = true;
    info.clientName = getString(message, "clientName");
    Json welcome;
    welcome["type"] = MSG_WELCOME;
    welcome["protocolVersion"] = PROTOCOL_VERSION;
    welcome["serverTime"] = nowMs;
    out.push_back({peer, welcome});
    return;
  }
  if (!info.greeted) {
    out.push_back({peer, makeError(ERR_NEED_HELLO, "say hello first")});
    return;
  }

  if (type == MSG_JOIN_ROOM) {
    if (info.inRoom) {
      out.push_back(
          {peer, makeError(ERR_ALREADY_IN_ROOM, "you are already seated")});
      return;
    }
    std::string typed = normalizeRoomCode(getString(message, "code"));
    if (typed != room.getCode()) {
      out.push_back(
          {peer, makeError(ERR_WRONG_CODE, "no room with that code")});
      return;
    }
    std::string token = getString(message, "token");
    if (!token.empty()) {
      if (room.rejoin(token, peer, out)) {
        info.inRoom = true;
      } else {
        out.push_back(
            {peer, makeError(ERR_BAD_TOKEN, "that token matches no seat")});
      }
      return;
    }
    if (room.isStarted()) {
      out.push_back(
          {peer, makeError(ERR_ALREADY_STARTED, "the game already started")});
      return;
    }
    std::string name = getString(message, "playerName", "Player");
    int colorIndex = getInt(message, "colorIndex");
    if (room.join(name, colorIndex, peer, out)) {
      info.inRoom = true;
    } else {
      out.push_back({peer, makeError(ERR_ROOM_FULL, "the room is full")});
    }
    return;
  }

  if (type == MSG_START_GAME || type == MSG_ACTION || type == MSG_LEAVE_ROOM) {
    if (!info.inRoom) {
      out.push_back({peer, makeError(ERR_NOT_IN_ROOM, "join the room first")});
      return;
    }
    if (type == MSG_START_GAME) {
      room.start(peer, message, nowMs, out);
    } else if (type == MSG_ACTION) {
      room.action(peer, message, nowMs, out);
    } else {
      room.leave(peer, out);
      info.inRoom = false;
    }
    return;
  }

  out.push_back(
      {peer, makeError(ERR_BAD_MESSAGE, "unknown message type " + type)});
}

void Server::flush(const std::vector<Outgoing> &out) {
  for (const Outgoing &outgoing : out) {
    pTransport->send(outgoing.peer, serializeMessage(outgoing.message));
  }
}
