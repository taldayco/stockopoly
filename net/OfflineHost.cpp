#include "OfflineHost.h"

OfflineHost::OfflineHost(std::unique_ptr<GameFactory> newFactory,
                         std::unique_ptr<Rng> newRng,
                         const std::string &clientName)
    : hub(), server(hub.makeServerTransport(), std::move(newFactory),
                    std::move(newRng)),
      session(hub.connectClient(), clientName) {}

ClientSession &OfflineHost::getSession() { return session; }

std::string OfflineHost::getRoomCode() const { return server.getRoomCode(); }

void OfflineHost::step(long long nowMs) { server.step(nowMs); }
