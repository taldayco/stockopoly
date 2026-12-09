#pragma once
#include <string>
#include <vector>

struct NetEvent {
  enum Kind { CONNECTED, DISCONNECTED, MESSAGE };
  Kind kind;
  int peer;
  std::string payload;
};

// one base type so the server and client never know if they are talking over
// a socket, an in process queue or a recording
class Transport {
public:
  virtual ~Transport() = default;
  virtual void send(int peer, const std::string &payload) = 0;
  virtual void poll(std::vector<NetEvent> &events) = 0;
  virtual void disconnect(int peer) = 0;
};
