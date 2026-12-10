#include <SFML/Graphics.hpp>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>

#include "../net/ClientSession.h"
#include "../net/MoneyRng.h"
#include "../net/OfflineHost.h"
#include "../net/RulesGame.h"
#include "../net/Server.h"
#include "../net/SfmlTransport.h"
#include "GameScreen.h"
#include "MenuScreen.h"

const unsigned short GAME_PORT = 7777;
const std::string LOCAL_HOST = "127.0.0.1";
const float VIEW_WIDTH = 1200.f;
const float VIEW_HEIGHT = 900.f;

static long long nowMs() {
  using namespace std::chrono;
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch())
      .count();
}

// keeps the 4:3 shape with bars at the sides or top and bottom so a resized
// window doesnt stretch the board
static void fitView(sf::RenderWindow &window) {
  sf::Vector2f size(window.getSize());
  // a minimized window has no size and would divide by zero
  if (size.x == 0.f || size.y == 0.f) {
    return;
  }
  float ratio = (size.x / size.y) / (VIEW_WIDTH / VIEW_HEIGHT);
  sf::View view(sf::FloatRect({0.f, 0.f}, {VIEW_WIDTH, VIEW_HEIGHT}));
  if (ratio > 1.f) {
    view.setViewport(
        sf::FloatRect({(1.f - 1.f / ratio) / 2.f, 0.f}, {1.f / ratio, 1.f}));
  } else {
    view.setViewport(sf::FloatRect({0.f, (1.f - ratio) / 2.f}, {1.f, ratio}));
  }
  window.setView(view);
}

int main() {
  sf::Font font;
  if (!font.openFromFile("impact.ttf")) {
    std::cout << "Could not load impact.ttf" << std::endl;
    return 1;
  }

  sf::RenderWindow window(sf::VideoMode({1200, 900}), "Stockopoly");
  window.setFramerateLimit(60);
  MenuScreen menu(window, font);

  std::unique_ptr<Server> pServer;
  std::unique_ptr<OfflineHost> pOffline;
  std::unique_ptr<ClientSession> pSession;
  std::unique_ptr<GameScreen> pGame;

  while (window.isOpen()) {
    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        window.close();
      } else if (pGame == nullptr) {
        menu.handleEvent(*event);
      }
    }

    fitView(window);
    window.clear(sf::Color(204, 255, 204));
    if (pServer != nullptr) {
      pServer->step(nowMs());
    }
    if (pOffline != nullptr) {
      pOffline->step(nowMs());
    }

    if (pGame != nullptr) {
      pGame->update();
      pGame->draw();
      if (pGame->isLeaving()) {
        pGame.reset();
        pSession.reset();
        pServer.reset();
        pOffline.reset();
      }
    } else {
      MenuScreen::Choice choice = menu.draw();
      std::string host = menu.getHost();
      std::string code = menu.getCode();

      if (choice == MenuScreen::DEBUG) {
        std::string name = menu.getName().empty() ? "Player 1" : menu.getName();
        pOffline =
            std::make_unique<OfflineHost>(std::make_unique<RulesGameFactory>(),
                                          std::make_unique<MoneyRng>(), name);
        pGame =
            std::make_unique<GameScreen>(window, font, pOffline->getSession(),
                                         pOffline->getRoomCode(), name, true);
        choice = MenuScreen::NONE;
      }
      if (choice == MenuScreen::CREATE) {
        std::unique_ptr<SfmlServerTransport> pListener =
            std::make_unique<SfmlServerTransport>(GAME_PORT);
        if (pListener->isListening()) {
          pServer = std::make_unique<Server>(
              std::move(pListener), std::make_unique<RulesGameFactory>(),
              std::make_unique<MoneyRng>());
          host = LOCAL_HOST;
          code = pServer->getRoomCode();
        } else {
          menu.setStatus("Could not host: port " + std::to_string(GAME_PORT) +
                         " is busy");
          choice = MenuScreen::NONE;
        }
      }
      if (choice != MenuScreen::NONE) {
        std::unique_ptr<SfmlClientTransport> pTransport =
            std::make_unique<SfmlClientTransport>(host, GAME_PORT);
        if (pTransport->isConnected()) {
          pSession = std::make_unique<ClientSession>(std::move(pTransport),
                                                     menu.getName());
          pGame = std::make_unique<GameScreen>(window, font, *pSession, code,
                                               menu.getName());
        } else {
          menu.setStatus("Connection: could not reach " + host);
        }
      }
    }
    window.display();
  }
  return 0;
}
