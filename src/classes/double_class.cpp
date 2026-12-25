#include <lavi/lang/lang.hpp>
#include <lavi/lang/classes.hpp>

#include "add_operators.hpp"

void create_double_class()
{
    lavi::lang::double_class = lavi::lang::klass::create_builtin("Double");

        lavi::lang::double_class->instance_functions["hash"] = std::make_shared<lavi::lang::function>("hash", [](lavi::lang::interpreter* interpreter) {
            double value = interpreter->current_context->self->as<double>();

            return lavi::lang::object::instantiate(interpreter, lavi::lang::integer_class, (lavi::lang::int_t)std::hash<double>{}(value));
        });

        lavi::lang::double_class->instance_functions["present?"] = std::make_shared<lavi::lang::function>("present?", [](lavi::lang::interpreter* interpreter) {
            double i = interpreter->current_context->self->as<double>();
            
            if(i == 0) {
                return lavi::lang::api::to_object(interpreter, false);
            }

            return lavi::lang::api::to_object(interpreter, true);
        });

        lavi::lang::double_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
            double value = interpreter->current_context->self->as<double>();

            return lavi::lang::api::to_object(interpreter, std::move(std::to_string(value)));
        });


    lavi::lang::add_operators<double>(lavi::lang::double_class);
}