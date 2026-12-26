#include "lavi/lang/lang.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/api.hpp"

#include "add_operators.hpp"

void create_integer_class()
{
    lavi::lang::integer_class = lavi::lang::klass::create_builtin("Integer");

    lavi::lang::integer_class->instance_functions["hash"] = std::make_shared<lavi::lang::function>("hash", [](lavi::lang::interpreter* interpreter) {
        auto value = interpreter->current_context->self->as<lavi::lang::int_t>();

        return lavi::lang::object::instantiate(interpreter, lavi::lang::integer_class, (lavi::lang::int_t)std::hash<lavi::lang::int_t>{}(value));
    });

    lavi::lang::integer_class->instance_functions["present?"] = std::make_shared<lavi::lang::function>("present?", [](lavi::lang::interpreter* interpreter) {
        lavi::lang::int_t i = interpreter->current_context->self->as<lavi::lang::int_t>();
        
        if(i == 0) {
            return lavi::lang::api::to_object(interpreter, false);
        }

        return lavi::lang::api::to_object(interpreter, true);
    });

    lavi::lang::integer_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
        lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

        return lavi::lang::api::to_object(interpreter, std::to_string(value));
    });

    lavi::lang::integer_class->instance_functions["inspect"] = std::make_shared<lavi::lang::function>("inspect", [](lavi::lang::interpreter* interpreter) {
        lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

        return lavi::lang::api::to_object(interpreter, std::to_string(value));
    });

    lavi::lang::integer_class->instance_functions["positive?"] = std::make_shared<lavi::lang::function>("positive?", [](lavi::lang::interpreter* interpreter) {
        lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

        if(value == 0) {
            return lavi::lang::api::to_object(interpreter, false);
        }

        return lavi::lang::api::to_object(interpreter, true);
    });

    lavi::lang::integer_class->instance_functions["times"] = std::make_shared<lavi::lang::function>("times", [](lavi::lang::interpreter* interpreter) {
        lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

        if(value <= 0) {
            return nullptr;
        }

        auto iterator_object = lavi::lang::api::to_object(interpreter, 0);

        for(lavi::lang::int_t i = 0; i < value; i++) {

            lavi::lang::api::yield(interpreter, { iterator_object });

            iterator_object->set_native(i + 1);
        }

        return nullptr;
    });

    lavi::lang::add_operators<lavi::lang::int_t>(lavi::lang::integer_class);
}