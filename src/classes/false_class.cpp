#include "lavi/lang/lang.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/error.hpp"
#include "lavi/lang/api.hpp"

void create_false_class()
{
  lavi::lang::false_class = lavi::lang::klass::create_builtin("False");

  /// @brief Get the hash of false, used to find it as a key of a Hash.
  /// @return Always 0.
  lavi::lang::false_class->instance_functions["hash"] = std::make_shared<lavi::lang::function>("hash", [](lavi::lang::interpreter* interpreter) {
    // All the objects of this class are the same key
    return lavi::lang::api::to_object(interpreter, 0);
  });

  /// @brief Check if the value is present.
  /// @return Always false.
  lavi::lang::false_class->instance_functions["present?"] = std::make_shared<lavi::lang::function>("present?", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, false);
  });

  /// @brief Convert the value to a string.
  /// @return The String "false".
  lavi::lang::false_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, "false");
  });

  /// @brief Logical or.
  /// @param other The object on the right side. It can be of any class.
  /// @return True if other is truthy, false otherwise.
  lavi::lang::false_class->instance_functions["||"] = std::make_shared<lavi::lang::function>("||", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
    auto other = interpreter->current_context->positional_params[0];
    return lavi::lang::api::to_object(interpreter, lavi::lang::api::is_truthy(interpreter, other));
  });
  
  /// @brief Logical not.
  /// @return Always true.
  lavi::lang::false_class->instance_functions["!"] = std::make_shared<lavi::lang::function>("!", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, true);
  });
  
  /// @brief Check if another object is also false.
  /// @param other The object to compare. It can be of any class.
  /// @return True if other is false, false otherwise.
  lavi::lang::false_class->instance_functions["=="] = std::make_shared<lavi::lang::function>("==", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
    auto other = interpreter->current_context->positional_params[0];
    return lavi::lang::api::to_object(interpreter, other->klass == lavi::lang::false_class);
  });

  /// @brief Logical and.
  /// @param other The object on the right side. It can be of any class.
  /// @return Always false.
  lavi::lang::false_class->instance_functions["&&"] = std::make_shared<lavi::lang::function>("&&", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, false);
  });
}