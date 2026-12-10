#pragma once
#include "GameView.h"
#include "Message.h"
#include "Transport.h"

#include <memory>
#include <string>
#include <vector>

struct ClientEvent {
  enum Kind {
    CONNECTED,
    DISCONNECTED,
    WELCOME,
    ROOM_JOINED,
    LOBBY,
    STATE,
    REJECTED,
    ERROR,
    ROOM_CLOSED,
    UNKNOWN
  };
  Kind kind = UNKNOWN;
  Json data;
  GameView view;
  std::vector<GameEvent> events;
};

class ClientSession {
public:
  ClientSession(std::unique_ptr<Transport> newTransport,
                const std::string &newClientName);
  ClientSession(const ClientSession &) = delete;
  ClientSession &operator=(const ClientSession &) = delete;

  void join(const std::string &code, const std::string &name, int colorIndex,
            const std::string &rejoinToken = "");
  void startGame(unsigned seed, int roundLimit, int marketOpenTicks,
                 int fillWithBots = 0,
                 const Json &localPlayers = Json::array());
  void sendAction(const std::string &name, const Json &args = Json::object(),
                  int actingPlayer = -1);
  void leave();
  void poll(std::vector<ClientEvent> &events);

  bool isConnected() const;
  int getPlayer() const;
  std::string getRoomCode() const;
  std::string getToken() const;

private:
  void sendJson(const Json &message);
  ClientEvent translate(const Json &message);

  std::unique_ptr<Transport> pTransport;
  std::string clientName;
  bool connected;
  int seat;
  std::string roomCode;
  std::string token;
};
