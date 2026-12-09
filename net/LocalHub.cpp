#include "LocalHub.h"

class LocalServerTransport : public Transport {
public:
  explicit LocalServerTransport(std::shared_ptr<LocalHub::State> newState)
      : pState(newState) {}

  void send(int peer, const std::string &payload) override {
    if (pState->connected.count(peer) > 0) {
      pState->toClient[peer].push_back({NetEvent::MESSAGE, 0, payload});
    }
  }

  void poll(std::vector<NetEvent> &events) override {
    while (!pState->toServer.empty()) {
      events.push_back(pState->toServer.front());
      pState->toServer.pop_front();
    }
  }

  void disconnect(int peer) override {
    if (pState->connected.erase(peer) == 0) {
      return;
    }
    pState->toClient[peer].push_back({NetEvent::DISCONNECTED, 0, ""});
  }

private:
  std::shared_ptr<LocalHub::State> pState;
};

class LocalClientTransport : public Transport {
public:
  LocalClientTransport(std::shared_ptr<LocalHub::State> newState, int newPeer)
      : pState(newState), peer(newPeer) {
    pState->connected.insert(peer);
    pState->toServer.push_back({NetEvent::CONNECTED, peer, ""});
    pState->toClient[peer].push_back({NetEvent::CONNECTED, 0, ""});
  }

  // dropping the transport counts as a disconnect so tests can fake a crash
  ~LocalClientTransport() override { disconnect(0); }

  void send(int, const std::string &payload) override {
    if (pState->connected.count(peer) > 0) {
      pState->toServer.push_back({NetEvent::MESSAGE, peer, payload});
    }
  }

  void poll(std::vector<NetEvent> &events) override {
    std::deque<NetEvent> &queue = pState->toClient[peer];
    while (!queue.empty()) {
      events.push_back(queue.front());
      queue.pop_front();
    }
  }

  void disconnect(int) override {
    if (pState->connected.erase(peer) == 0) {
      return;
    }
    pState->toServer.push_back({NetEvent::DISCONNECTED, peer, ""});
    pState->toClient[peer].push_back({NetEvent::DISCONNECTED, 0, ""});
  }

private:
  std::shared_ptr<LocalHub::State> pState;
  int peer;
};

LocalHub::LocalHub() : pState(std::make_shared<State>()) {}

std::unique_ptr<Transport> LocalHub::makeServerTransport() {
  return std::make_unique<LocalServerTransport>(pState);
}

std::unique_ptr<Transport> LocalHub::connectClient() {
  return std::make_unique<LocalClientTransport>(pState, pState->nextPeer++);
}

int LocalHub::countConnected() const {
  return static_cast<int>(pState->connected.size());
}
