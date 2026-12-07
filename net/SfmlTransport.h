#pragma once
#include "Transport.h"

#include <SFML/Network.hpp>
#include <map>
#include <memory>
#include <string>

class SfmlServerTransport : public Transport {
public:
  explicit SfmlServerTransport(unsigned short port);
  SfmlServerTransport(const SfmlServerTransport &) = delete;
  SfmlServerTransport &operator=(const SfmlServerTransport &) = delete;

  bool isListening() const;
  void send(int peer, const std::string &payload) override;
  void poll(std::vector<NetEvent> &events) override;
  void disconnect(int peer) override;

private:
  sf::TcpListener listener;
  bool listening;
  std::map<int, std::unique_ptr<sf::TcpSocket>> sockets;
  int nextPeer;
};

class SfmlClientTransport : public Transport {
public:
  SfmlClientTransport(const std::string &host, unsigned short port);
  SfmlClientTransport(const SfmlClientTransport &) = delete;
  SfmlClientTransport &operator=(const SfmlClientTransport &) = delete;

  bool isConnected() const;
  void send(int peer, const std::string &payload) override;
  void poll(std::vector<NetEvent> &events) override;
  void disconnect(int peer) override;

private:
  sf::TcpSocket socket;
  bool connected;
  bool announced;
  bool dropped;
};
