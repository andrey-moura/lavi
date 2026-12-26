#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace store {
  class product {
  public:
    product(const std::string& name, double price, int stock)
      : m_name(name), m_price(price), m_stock(stock) {}

    const std::string& name() const { return m_name; }
    double price() const { return m_price; }
    int stock() const { return m_stock; }

    bool is_available() const { return m_stock > 0; }

    void set_price(double price) { m_price = price; }

    void add_stock(short amount) { m_stock += amount; }

    void sell() {
      if (m_stock == 0) {
        throw std::runtime_error(m_name + " is sold out");
      }

      m_stock--;
    }

    static std::string category() { return "general"; }

  private:
    void hidden() {}

    std::string m_name;
    double m_price;
    int m_stock;
  };

  // The constructor has a parameter with a default value
  class label {
  public:
    label(const std::string& text, int copies = 1)
      : m_text(text), m_copies(copies) {}

    int copies() const { return m_copies; }

  private:
    std::string m_text;
    int m_copies;
  };

  inline std::string currency() { return "BRL"; }
}

inline double circle_area(double radius) {
  return M_PI * radius * radius;
}

inline int add_tax(int price, int percent = 10) {
  return price + price * percent / 100;
}
