#include "StockChart.h"

#include <string>

const float LABEL_WIDTH = 44.f;

StockChart::StockChart(sf::RenderWindow &newWindow, const sf::Font &newFont)
    : window(newWindow), font(newFont) {}

void StockChart::draw(const std::vector<int> &history, sf::FloatRect area) {
  sf::RectangleShape panel(area.size);
  panel.setPosition(area.position);
  panel.setFillColor(sf::Color(255, 255, 255, 170));
  panel.setOutlineThickness(2.f);
  panel.setOutlineColor(sf::Color::Black);
  window.draw(panel);
  if (history.size() < 2) {
    return;
  }
  drawTrend(history,
            sf::FloatRect(area.position + sf::Vector2f(LABEL_WIDTH, 0.f),
                          area.size - sf::Vector2f(LABEL_WIDTH, 0.f)));

  int low = 0;
  int high = 0;
  findRange(history, low, high);
  sf::Text highLabel(font, "$" + std::to_string(high), 14);
  highLabel.setFillColor(sf::Color::Black);
  highLabel.setPosition(area.position + sf::Vector2f(4.f, 2.f));
  window.draw(highLabel);
  sf::Text lowLabel(font, "$" + std::to_string(low), 14);
  lowLabel.setFillColor(sf::Color::Black);
  lowLabel.setPosition(
      {area.position.x + 4.f, area.position.y + area.size.y - 22.f});
  window.draw(lowLabel);
}

void StockChart::drawTrend(const std::vector<int> &history,
                           sf::FloatRect area) {
  if (history.size() < 2) {
    return;
  }
  int low = 0;
  int high = 0;
  findRange(history, low, high);
  // a flat history has no range to scale by and would divide by zero
  if (high == low) {
    high++;
    low--;
  }
  sf::Color color = history.back() >= history.front() ? UP_COLOR : DOWN_COLOR;
  sf::Color fill = color;
  fill.a = 60;
  float bottom = area.position.y + area.size.y - 6.f;
  int count = static_cast<int>(history.size());

  sf::VertexArray shade(sf::PrimitiveType::TriangleStrip, count * 2);
  sf::VertexArray line(sf::PrimitiveType::LineStrip, count);
  // sfml lines are one pixel wide, so a second copy one pixel down thickens it
  sf::VertexArray thick(sf::PrimitiveType::LineStrip, count);
  for (int i = 0; i < count; i++) {
    sf::Vector2f point = pointAt(history, i, area, low, high);
    shade[i * 2].position = point;
    shade[i * 2].color = fill;
    shade[i * 2 + 1].position = {point.x, bottom};
    shade[i * 2 + 1].color = fill;
    line[i].position = point;
    line[i].color = color;
    thick[i].position = point + sf::Vector2f(0.f, 1.f);
    thick[i].color = color;
  }
  window.draw(shade);
  window.draw(line);
  window.draw(thick);

  sf::CircleShape dot(4.f);
  dot.setOrigin({4.f, 4.f});
  dot.setFillColor(color);
  dot.setPosition(pointAt(history, count - 1, area, low, high));
  window.draw(dot);
}

void StockChart::findRange(const std::vector<int> &history, int &low,
                           int &high) const {
  low = history[0];
  high = history[0];
  for (int price : history) {
    low = price < low ? price : low;
    high = price > high ? price : high;
  }
}

sf::Vector2f StockChart::pointAt(const std::vector<int> &history, int index,
                                 sf::FloatRect area, int low, int high) const {
  float left = area.position.x + 6.f;
  float width = area.size.x - 14.f;
  float top = area.position.y + 8.f;
  float height = area.size.y - 14.f;
  float x = left + width * index / static_cast<float>(history.size() - 1);
  float y =
      top + height * (high - history[index]) / static_cast<float>(high - low);
  return {x, y};
}
