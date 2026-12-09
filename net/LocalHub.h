#pragma once
#include "Transport.h"

#include <deque>
#include <map>
#include <memory>
#include <set>

class LocalHub {
public:
  struct State {
    std::deque<NetEvent> toServer;
    std::map<int, std::deque<NetEvent>> toClient;
    std::set<int> connected;
    int nextPeer = 1;
  };

  LocalHub();
  std::unique_ptr<Transport> makeServerTransport();
  std::unique_ptr<Transport> connectClient();
  int countConnected() const;

private:
  std::shared_ptr<State> pState;
};
