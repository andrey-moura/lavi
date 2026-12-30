#include "lavi/lang/object.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/api.hpp"

void create_class_class()
{
  lavi::lang::class_class = lavi::lang::klass::create_builtin("Class");

  /// @brief Find a class by its name.
  /// @param name A String with the name of the class.
  /// @return The class.
  /// @throws lavi::lang::exception A TypeError when name is not a String, or an
  /// UndefinedClassError when the class does not exist.
  lavi::lang::class_class->functions["find"] = std::make_shared<lavi::lang::function>("find", std::initializer_list<std::string>{ "name" }, [](lavi::lang::interpreter* interpreter) {
    const auto& name = interpreter->current_context->positional_params[0];

    if(name->klass != lavi::lang::string_class) {
      throw lavi::lang::exception(
        interpreter,
        "The name of a class must be a String, but it is a " + name->klass->name,
        lavi::lang::type_error_class
      );
    }

    const std::string& class_name = name->as<std::string>();
    auto klass = interpreter->find_class(class_name);

    if(!klass) {
      throw lavi::lang::exception(
        interpreter,
        class_name,
        lavi::lang::undefined_class_error_class
      );
    }

    return lavi::lang::api::to_object(interpreter, klass);
  });
}
