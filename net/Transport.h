#pragma once
#include <string>
#include <vector>

struct NetEvent {
  enum Kind { CONNECTED, DISCONNECTED, MESSAGE };
  Kind kind;
  int peer;
  std::string payload;
};

class Transport {
public:
  virtual ~Transport() = default;
  virtual void send(int peer, const std::string &payload) = 0;
  virtual void poll(std::vector<NetEvent> &events) = 0;
  virtual void disconnect(int peer) = 0;
};
