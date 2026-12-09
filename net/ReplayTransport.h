#pragma once
#include "Transport.h"

class ReplayTransport : public Transport {
public:
  explicit ReplayTransport(const std::vector<NetEvent> &newScript,
                           int newEventsPerPoll = 1);

  void send(int peer, const std::string &payload) override;
  void poll(std::vector<NetEvent> &events) override;
  void disconnect(int peer) override;

  const std::vector<std::string> &getSent() const;
  bool isDisconnected() const;
  int countRemaining() const;

private:
  std::vector<NetEvent> script;
  int cursor;
  int eventsPerPoll;
  std::vector<std::string> sent;
  bool disconnected;
};
