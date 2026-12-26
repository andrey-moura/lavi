#pragma once

#include <string>

#include "product.hpp"

namespace store {
  class cart {
  public:
    void add(const std::string& name) { m_last = name; }

    // Returns a class of the other header
    product last() const { return product(m_last, 5.0, 1); }

  private:
    std::string m_last;
  };
}
