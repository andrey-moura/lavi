#include <lavi/lang/lang.hpp>
#include <lavi/lang/interpreter.hpp>
#include <lavi/lang/api.hpp>

#include "lavi/lang/api.hpp"

void create_null_class()
{
    lavi::lang::null_class = lavi::lang::klass::create_builtin("Null");

    lavi::lang::null_class->instance_functions["hash"] = std::make_shared<lavi::lang::function>("hash", [](lavi::lang::interpreter* interpreter) {
        // All the objects of this class are the same key
        return lavi::lang::api::to_object(interpreter, 2);
    });

    lavi::lang::null_class->instance_functions["present?"] = std::make_shared<lavi::lang::function>("present?", [](lavi::lang::interpreter* interpreter) {
        return lavi::lang::api::to_object(interpreter, false);
    });
    
    lavi::lang::null_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
        std::string str = "null";
        return lavi::lang::api::to_object( interpreter, std::move(str) );
    });
    
    lavi::lang::null_class->instance_functions["=="] = std::make_shared<lavi::lang::function>("==", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
        return lavi::lang::api::to_object(interpreter, interpreter->current_context->positional_params[0]->klass == lavi::lang::null_class);
    });

    lavi::lang::null_class->instance_functions["!="] = std::make_shared<lavi::lang::function>("!=", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
        return lavi::lang::api::to_object(interpreter, interpreter->current_context->positional_params[0]->klass != lavi::lang::null_class);
    });
}