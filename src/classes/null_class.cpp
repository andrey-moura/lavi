#include "lavi/lang/lang.hpp"
#include "lavi/lang/interpreter.hpp"
#include "lavi/lang/api.hpp"

#include "lavi/lang/api.hpp"

void create_null_class()
{
  /// @brief The class of null, which represents the absence of a value.
  lavi::lang::null_class = lavi::lang::klass::create_builtin("Null");

  /// @brief Get the hash of null, used to find it as a key of a Hash.
  /// @return Always 2.
  lavi::lang::null_class->define_instance_function("hash", [](lavi::lang::interpreter* interpreter) {
    // All the objects of this class are the same key
    return lavi::lang::api::to_object(interpreter, 2);
  });

  /// @brief Check if the value is present.
  /// @return Always false.
  lavi::lang::null_class->define_instance_function("present?", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, false);
  });
  
  /// @brief Convert the value to a string.
  /// @return The String "null".
  lavi::lang::null_class->define_instance_function("to_string", [](lavi::lang::interpreter* interpreter) {
    std::string str = "null";
    return lavi::lang::api::to_object( interpreter, std::move(str) );
  });
  
  /// @brief Check if another object is also null.
  /// @param other The object to compare. It can be of any class.
  /// @return True if other is null, false otherwise.
  lavi::lang::null_class->define_instance_function("==", {"other"}, [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, interpreter->current_context->positional_params[0]->klass == lavi::lang::null_class);
  });

  /// @brief Check if another object is not null.
  /// @param other The object to compare. It can be of any class.
  /// @return True if other is not null, false otherwise.
  lavi::lang::null_class->define_instance_function("!=", {"other"}, [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, interpreter->current_context->positional_params[0]->klass != lavi::lang::null_class);
  });
}