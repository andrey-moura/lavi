#include "lavi/lang/lang.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/api.hpp"
#include "lavi/lang/error.hpp"

void create_true_class()
{
  lavi::lang::true_class = lavi::lang::klass::create_builtin("True");

  /// @brief Get the hash of true, used to find it as a key of a Hash.
  /// @return Always 1.
  lavi::lang::true_class->instance_functions["hash"] = std::make_shared<lavi::lang::function>("hash", [](lavi::lang::interpreter* interpreter) {
    // All the objects of this class are the same key
    return lavi::lang::api::to_object(interpreter, 1);
  });

  /// @brief Convert the value to a string.
  /// @return The String "true".
  lavi::lang::true_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, "true");
  });

  /// @brief Check if the value is present.
  /// @return Always true.
  lavi::lang::true_class->instance_functions["present?"] = std::make_shared<lavi::lang::function>("present?", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, true);
  });
  
  /// @brief Check if another object is also true.
  /// @param other The object to compare. It can be of any class.
  /// @return True if other is true, false otherwise.
  lavi::lang::true_class->instance_functions["=="] = std::make_shared<lavi::lang::function>("==", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, interpreter->current_context->positional_params[0]->klass == lavi::lang::true_class);
  });
  
  /// @brief Logical or.
  /// @param other The object on the right side. It can be of any class.
  /// @return Always true.
  lavi::lang::true_class->instance_functions["||"] = std::make_shared<lavi::lang::function>("||", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, true);
  });
  
  /// @brief Logical not.
  /// @return Always false.
  lavi::lang::true_class->instance_functions["!"] = std::make_shared<lavi::lang::function>("!", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, false);
  });
  
  /// @brief Logical and.
  /// @param other The object on the right side. It can be of any class.
  /// @return True if other is truthy, false otherwise.
  lavi::lang::true_class->instance_functions["&&"] = std::make_shared<lavi::lang::function>("&&", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
    std::shared_ptr<lavi::lang::object> other = interpreter->current_context->positional_params[0];

    return lavi::lang::api::to_object(interpreter, lavi::lang::api::is_truthy(interpreter, other));
  });
}