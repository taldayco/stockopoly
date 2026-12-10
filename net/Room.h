#pragma once
#include "Game.h"
#include "Message.h"
#include "Rng.h"

#include <memory>
#include <string>
#include <vector>

const int MAX_SEATS = 4;
const int MIN_PLAYERS = 2;
const long long BURST_INTERVAL_MS = 300;
const long long REJOIN_WINDOW_MS = 10 * 60 * 1000;
const long long HOST_HANDOFF_MS = 60 * 1000;

struct Seat {
  int index = 0;
  std::string name;
  int colorIndex = 0;
  std::string token;
  int peer = -1;
  bool connected = false;
  bool left = false;
  bool isBot = false;
  long long disconnectedAtMs = 0;
};

// room functions fill a list of these instead of sending so the room never
// needs the transport and tests can read what would have gone out
struct Outgoing {
  int peer;
  Json message;
};

class Room {
public:
  Room(const std::string &newCode, GameFactory &newFactory, Rng &newRng);
  Room(const Room &) = delete;
  Room &operator=(const Room &) = delete;

  std::string getCode() const;
  bool isStarted() const;
  bool isFinished() const;
  int getHostPlayer() const;
  const std::vector<Seat> &getPlayers() const;
  int findPlayerByPeer(int peer) const;
  bool ownsPlayer(int peer, int seat) const;
  int countActive() const;
  int countConnected() const;
  Game *getGame() const;

  bool join(const std::string &name, int colorIndex, int peer,
            std::vector<Outgoing> &out);
  bool rejoin(const std::string &token, int peer, std::vector<Outgoing> &out);
  void leave(int peer, std::vector<Outgoing> &out);
  void onDisconnect(int peer, long long nowMs, std::vector<Outgoing> &out);
  void start(int peer, const Json &message, long long nowMs,
             std::vector<Outgoing> &out);
  void action(int peer, const Json &message, long long nowMs,
              std::vector<Outgoing> &out);
  void tick(long long nowMs, std::vector<Outgoing> &out);
  Json lobbyMessage() const;

private:
  Json playersJson() const;
  Json stateMessage(const std::vector<GameEvent> &extraEvents);
  void broadcast(const Json &message, std::vector<Outgoing> &out) const;
  void sendTo(int peer, const Json &message, std::vector<Outgoing> &out) const;
  void sendJoined(const Seat &seat, std::vector<Outgoing> &out) const;
  void announce(const std::string &eventType, int seat,
                std::vector<Outgoing> &out);
  int addPlayer(const std::string &name, int colorIndex, int peer, bool isBot);
  void removePlayer(int index, std::vector<Outgoing> &out);
  bool pickHost(std::vector<Outgoing> &out);
  bool hostIsGone(long long nowMs) const;

  std::string code;
  GameFactory &factory;
  Rng &rng;
  std::vector<Seat> seats;
  int hostSeat;
  std::unique_ptr<Game> pGame;
  long long lastBurstMs;
};
