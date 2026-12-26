#include <iostream>
#include <lavi/lang/api.hpp>

using namespace lavi::lang;

int main()
{
    interpreter engine;
    auto& variables = engine.global_context->variables;

    variables["price"] = api::to_object(&engine, 80);
    auto total = api::evaluate(&engine, "discount.lv");

    std::cout << "Total: " << total->as<int_t>() << std::endl;
}
