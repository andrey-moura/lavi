#include "lavi/lang/lang.hpp"
#include "lavi/lang/interpreter.hpp"

std::string lavi::lang::interpreter_context::fully_qualified_name(std::string_view name) const {
  if(klass) {
    return klass->name + "::" + std::string(name);
  }
  return std::string(name);
}

std::map<std::string, std::shared_ptr<lavi::lang::function>, std::less<>> lavi::lang::interpreter_context::default_functions;

std::shared_ptr<lavi::lang::function> lavi::lang::interpreter_context::find_function(std::string_view name) const {
  if(auto it = functions.find(name); it != functions.end()) {
    return it->second;
  }

  for(auto* object = functions_object.get(); object; object = object->base_instance.get()) {
    if(!object->klass) {
      continue;
    }

    auto& class_functions = object->klass->instance_functions;

    if(auto it = class_functions.find(name); it != class_functions.end()) {
      return it->second;
    }
  }

  if(auto it = default_functions.find(name); it != default_functions.end()) {
    return it->second;
  }

  return nullptr;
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

void lavi::lang::interpreter_context::set_lexical_parent_of_block(
  std::shared_ptr<lavi::lang::interpreter_context> parent
) {
  if(parent) {
    given_block = parent->given_block;
    given_native_block = parent->given_native_block;
    given_block_lexical_context = parent->given_block_lexical_context;
  }

  lexical_parent = std::move(parent);
}

void lavi::lang::interpreter_context::set_parameter(const std::string& name, std::shared_ptr<lavi::lang::object> value) {
  variables[name] = std::move(value);
  parameters.insert(name);
}
