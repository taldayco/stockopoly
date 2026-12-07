#pragma once
#include "Game.h"
#include "Rng.h"
#include "Room.h"
#include "Transport.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

class Server {
public:
  Server(std::unique_ptr<Transport> newTransport,
         std::unique_ptr<GameFactory> newFactory, std::unique_ptr<Rng> newRng);
  Server(const Server &) = delete;
  Server &operator=(const Server &) = delete;

  void step(long long nowMs);

  std::string getRoomCode() const;
  const Room &getRoom() const;
  int countPeers() const;

private:
  struct PeerInfo {
    bool greeted = false;
    bool inRoom = false;
    std::string clientName;
  };

  void handleEvent(const NetEvent &event, long long nowMs,
                   std::vector<Outgoing> &out);
  void handleMessage(int peer, const Json &message, long long nowMs,
                     std::vector<Outgoing> &out);
  void flush(const std::vector<Outgoing> &out);

  std::unique_ptr<Transport> pTransport;
  std::unique_ptr<GameFactory> pFactory;
  std::unique_ptr<Rng> pRng;
  Room room;
  std::map<int, PeerInfo> peers;
  std::vector<int> dropAfterFlush;
};
