#include "lavi/lang/api.hpp"
#include "lavi/lang/classes.hpp"

void create_function_class()
{
  /// @brief A function of a class, such as the items of String.functions.
  lavi::lang::function_class = lavi::lang::klass::create_builtin("Function");

  /// @brief Get the name of the function.
  /// @return A String.
  lavi::lang::function_class->define_instance_function("name", [](lavi::lang::interpreter* interpreter) {
    const auto& function = interpreter->current_context->self->as<std::shared_ptr<lavi::lang::function>>();

    return lavi::lang::api::to_object(interpreter, function->name);
  });

  /// @brief Get where the function is defined, in C++ or in Lavi.
  /// @return A Hash with the file, a String, and the line, an Integer which starts at 1.
  /// It is null when the position is not known.
  lavi::lang::function_class->define_instance_function("position", [](lavi::lang::interpreter* interpreter) {
    const auto& function = interpreter->current_context->self->as<std::shared_ptr<lavi::lang::function>>();

    return function->position.to_object(interpreter);
  });

  /// @brief Get the functions which are called without a class, such as out.
  /// @return An Array of Function, sorted by name.
  lavi::lang::function_class->define_function("globals", [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>> objects;

    for(const auto& [name, function] : interpreter->global_context->functions) {
      objects.push_back(lavi::lang::api::to_object(interpreter, function));
    }

    return lavi::lang::api::to_object(interpreter, std::move(objects));
  });
}
