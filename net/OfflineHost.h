#pragma once
#include "ClientSession.h"
#include "Game.h"
#include "LocalHub.h"
#include "Rng.h"
#include "Server.h"

#include <memory>
#include <string>

// the same server running inside the client, for playing on one computer
class OfflineHost {
public:
  OfflineHost(std::unique_ptr<GameFactory> newFactory,
              std::unique_ptr<Rng> newRng, const std::string &clientName);
  OfflineHost(const OfflineHost &) = delete;
  OfflineHost &operator=(const OfflineHost &) = delete;

  ClientSession &getSession();
  std::string getRoomCode() const;
  void step(long long nowMs);

private:
  LocalHub hub;
  Server server;
  ClientSession session;
};
