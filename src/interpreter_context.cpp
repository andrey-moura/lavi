#include "lavi/lang/interpreter_context.hpp"
#include "lavi/lang/class.hpp"

std::string lavi::lang::interpreter_context::fully_qualified_name(std::string_view name) const {
    if(klass) {
        return klass->name + "::" + std::string(name);
    }
    return std::string(name);
}

void lavi::lang::interpreter_context::use_lexical_context_of(const lavi::lang::function& function) {
    if(!function.lexical_context) {
        return;
    }

    lexical_parent = function.lexical_context;

    if(!given_block && !given_native_block && function.lexical_given_block.childrens().size()) {
        given_block = &function.lexical_given_block;
        given_block_lexical_context = function.lexical_context->given_block_lexical_context;
    }
}

void lavi::lang::interpreter_context::set_parameter(const std::string& name, std::shared_ptr<lavi::lang::object> value) {
    variables[name] = std::move(value);
    parameters.insert(name);
}
