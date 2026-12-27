#include <iostream>
#include "lavi/lang/api.hpp"

using namespace lavi::lang;

int main()
{
  api engine;
  engine.declare("price", 80);

  auto total = engine.evaluate("discount.lv");

  std::cout << "Total: " << total->as<int_t>() << std::endl;
}
