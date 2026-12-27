#include <iostream>
#include "lavi/lang/api.hpp"

using namespace lavi::lang;

int main()
{
  api engine;
  auto& variables = engine.interpreter()->global_context->variables;

  variables["price"] = engine.to_object(80);
  auto total = engine.evaluate("discount.lv");

  std::cout << "Total: " << total->as<int_t>() << std::endl;
}
