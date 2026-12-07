#include "ReplayTransport.h"

ReplayTransport::ReplayTransport(const std::vector<NetEvent> &newScript,
                                 int newEventsPerPoll)
    : script(newScript), cursor(0),
      eventsPerPoll(newEventsPerPoll < 1 ? 1 : newEventsPerPoll),
      disconnected(false) {}

void ReplayTransport::send(int, const std::string &payload) {
  if (!disconnected) {
    sent.push_back(payload);
  }
}

void ReplayTransport::poll(std::vector<NetEvent> &events) {
  if (disconnected) {
    return;
  }
  int delivered = 0;
  while (delivered < eventsPerPoll &&
         cursor < static_cast<int>(script.size())) {
    events.push_back(script[cursor]);
    cursor++;
    delivered++;
  }
}

void ReplayTransport::disconnect(int) { disconnected = true; }

const std::vector<std::string> &ReplayTransport::getSent() const {
  return sent;
}

bool ReplayTransport::isDisconnected() const { return disconnected; }

int ReplayTransport::countRemaining() const {
  return static_cast<int>(script.size()) - cursor;
}
