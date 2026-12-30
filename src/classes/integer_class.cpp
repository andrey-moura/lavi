#include "lavi/lang/lang.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/api.hpp"

#include "add_operators.hpp"

void create_integer_class()
{
  lavi::lang::integer_class = lavi::lang::klass::create_builtin("Integer");

  /// @brief Calculate the hash of the number, used to find it as a key of a Hash.
  /// @return An Integer. Equal numbers of this class have the same hash.
  lavi::lang::integer_class->instance_functions["hash"] = std::make_shared<lavi::lang::function>("hash", [](lavi::lang::interpreter* interpreter) {
    auto value = interpreter->current_context->self->as<lavi::lang::int_t>();

    return lavi::lang::object::instantiate(interpreter, lavi::lang::integer_class, (lavi::lang::int_t)std::hash<lavi::lang::int_t>{}(value));
  });

  /// @brief Check if the number is different from zero.
  /// @return False if the number is zero, true otherwise.
  lavi::lang::integer_class->instance_functions["present?"] = std::make_shared<lavi::lang::function>("present?", [](lavi::lang::interpreter* interpreter) {
    lavi::lang::int_t i = interpreter->current_context->self->as<lavi::lang::int_t>();
    
    if(i == 0) {
      return lavi::lang::api::to_object(interpreter, false);
    }

    return lavi::lang::api::to_object(interpreter, true);
  });

  /// @brief Convert the number to a string, in base 10.
  /// @return A String.
  lavi::lang::integer_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
    lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

    return lavi::lang::api::to_object(interpreter, std::to_string(value));
  });

  /// @brief Get the number as it is written in the code. Same as to_string.
  /// @return A String.
  lavi::lang::integer_class->instance_functions["inspect"] = std::make_shared<lavi::lang::function>("inspect", [](lavi::lang::interpreter* interpreter) {
    lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

    return lavi::lang::api::to_object(interpreter, std::to_string(value));
  });

  /// @brief Check if the number is different from zero.
  /// @note It also returns true for negative numbers.
  /// @return False if the number is zero, true otherwise.
  lavi::lang::integer_class->instance_functions["positive?"] = std::make_shared<lavi::lang::function>("positive?", [](lavi::lang::interpreter* interpreter) {
    lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

    if(value == 0) {
      return lavi::lang::api::to_object(interpreter, false);
    }

    return lavi::lang::api::to_object(interpreter, true);
  });

  /// @brief Call the given block once for each number from 0 to the value minus 1.
  /// @note All the calls receive the same object, which changes after each one.
  /// @return null. The block is not called when the number is zero or negative.
  /// @throws std::runtime_error When the number is positive and no block is given.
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