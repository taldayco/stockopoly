#include "SfmlTransport.h"

#include <optional>

// a non blocking send can stop halfway through a packet, so sends block for
// the moment it takes and only receives stay non blocking
static void sendBlocking(sf::TcpSocket &socket, const std::string &payload) {
  sf::Packet packet;
  packet << payload;
  socket.setBlocking(true);
  socket.send(packet);
  socket.setBlocking(false);
}

static bool receiveAll(sf::TcpSocket &socket, int peer,
                       std::vector<NetEvent> &events) {
  while (true) {
    sf::Packet packet;
    sf::Socket::Status status = socket.receive(packet);
    if (status == sf::Socket::Status::Done) {
      std::string payload;
      packet >> payload;
      events.push_back({NetEvent::MESSAGE, peer, payload});
    } else if (status == sf::Socket::Status::NotReady ||
               status == sf::Socket::Status::Partial) {
      return true;
    } else {
      return false;
    }
  }
}

SfmlServerTransport::SfmlServerTransport(unsigned short port)
    : listening(false), nextPeer(1) {
  listening = listener.listen(port) == sf::Socket::Status::Done;
  listener.setBlocking(false);
}

bool SfmlServerTransport::isListening() const { return listening; }

void SfmlServerTransport::send(int peer, const std::string &payload) {
  auto it = sockets.find(peer);
  if (it != sockets.end()) {
    sendBlocking(*it->second, payload);
  }
}

void SfmlServerTransport::poll(std::vector<NetEvent> &events) {
  if (!listening) {
    return;
  }
  while (true) {
    std::unique_ptr<sf::TcpSocket> pSocket = std::make_unique<sf::TcpSocket>();
    if (listener.accept(*pSocket) != sf::Socket::Status::Done) {
      break;
    }
    pSocket->setBlocking(false);
    int peer = nextPeer++;
    sockets[peer] = std::move(pSocket);
    events.push_back({NetEvent::CONNECTED, peer, ""});
  }
  for (auto it = sockets.begin(); it != sockets.end();) {
    if (receiveAll(*it->second, it->first, events)) {
      ++it;
    } else {
      events.push_back({NetEvent::DISCONNECTED, it->first, ""});
      it = sockets.erase(it);
    }
  }
}

void SfmlServerTransport::disconnect(int peer) {
  auto it = sockets.find(peer);
  if (it != sockets.end()) {
    it->second->disconnect();
    sockets.erase(it);
  }
}

SfmlClientTransport::SfmlClientTransport(const std::string &host,
                                         unsigned short port)
    : connected(false), announced(false), dropped(false) {
  std::optional<sf::IpAddress> address = sf::IpAddress::resolve(host);
  if (address.has_value()) {
    connected = socket.connect(*address, port, sf::seconds(2.f)) ==
                sf::Socket::Status::Done;
  }
  socket.setBlocking(false);
}

bool SfmlClientTransport::isConnected() const { return connected; }

void SfmlClientTransport::send(int, const std::string &payload) {
  if (connected) {
    sendBlocking(socket, payload);
  }
}

void SfmlClientTransport::poll(std::vector<NetEvent> &events) {
  if (dropped) {
    dropped = false;
    events.push_back({NetEvent::DISCONNECTED, 0, ""});
    return;
  }
  if (!connected) {
    return;
  }
  if (!announced) {
    announced = true;
    events.push_back({NetEvent::CONNECTED, 0, ""});
  }
  if (!receiveAll(socket, 0, events)) {
    connected = false;
    events.push_back({NetEvent::DISCONNECTED, 0, ""});
  }
}

void SfmlClientTransport::disconnect(int) {
  if (!connected) {
    return;
  }
  socket.disconnect();
  connected = false;
  dropped = true;
}
