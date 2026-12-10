#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

const sf::Color UP_COLOR(0, 140, 0);
const sf::Color DOWN_COLOR(200, 30, 30);

// draws a price history as a line graph out of sfml vertex arrays
class StockChart {
public:
  StockChart(sf::RenderWindow &newWindow, const sf::Font &newFont);

  void draw(const std::vector<int> &history, sf::FloatRect area);
  void drawTrend(const std::vector<int> &history, sf::FloatRect area);

private:
  void findRange(const std::vector<int> &history, int &low, int &high) const;
  sf::Vector2f pointAt(const std::vector<int> &history, int index,
                       sf::FloatRect area, int low, int high) const;

  sf::RenderWindow &window;
  const sf::Font &font;
};
