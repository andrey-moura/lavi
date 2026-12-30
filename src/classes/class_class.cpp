#include "lavi/lang/object.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/api.hpp"

void create_class_class()
{
  /// @brief The class of all classes. It also has functions to find them.
  lavi::lang::class_class = lavi::lang::klass::create_builtin("Class");

  /// @brief Find a class by its name.
  /// @param name A String with the name of the class.
  /// @return The class.
  /// @throws lavi::lang::exception A TypeError when name is not a String, or an
  /// UndefinedClassError when the class does not exist.
  lavi::lang::class_class->define_function("find", { "name" }, [](lavi::lang::interpreter* interpreter) {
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

  /// @brief Get all the classes: the ones of Lavi, of the imported extensions and of the
  /// program.
  /// @return An Array of classes, sorted by name.
  lavi::lang::class_class->define_function("all", [](lavi::lang::interpreter* interpreter) {
    std::map<std::string, std::shared_ptr<lavi::lang::klass>> classes;

    for(const auto& [name, object] : interpreter->global_context->variables) {
      if(object && object->klass == lavi::lang::class_class) {
        const auto& klass = object->as<std::shared_ptr<lavi::lang::klass>>();

        // A variable can also have a class as its value
        if(klass->name == name) {
          classes[name] = klass;
        }
      }
    }

    std::vector<std::shared_ptr<lavi::lang::object>> objects;
    objects.reserve(classes.size());

    for(const auto& [name, klass] : classes) {
      objects.push_back(lavi::lang::api::to_object(interpreter, klass));
    }

    return lavi::lang::api::to_object(interpreter, std::move(objects));
  });
}
