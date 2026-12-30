#include <filesystem>
#include <iostream>

#include "lavi/lang/lang.hpp"
#include "lavi/lang/interpreter.hpp"
#include "lavi/lang/extension.hpp"
#include "lavi/lang/api.hpp"
#include "lavi/lang/exception.hpp"

void create_path_class()
{
  lavi::lang::path_class = lavi::lang::klass::create_builtin("Path");

  /// @brief Get the temporary directory of the system.
  /// @return A new Path.
  lavi::lang::path_class->instance_functions["temp"] = std::make_shared<lavi::lang::function>("temp", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::object::create(interpreter, lavi::lang::path_class, std::move(std::filesystem::temp_directory_path()));
  });

  /// @brief Create the path.
  /// @param path A String, a Path or a Dir.
  lavi::lang::path_class->instance_functions["init"] = std::make_shared<lavi::lang::function>("init", std::initializer_list<std::string>{"path"}, [](lavi::lang::interpreter* interpreter) {
    auto object = interpreter->current_context->self;
    auto param = interpreter->current_context->positional_params[0];

    if(param->klass == lavi::lang::path_class || param->klass->name == "Dir") {
      object->set_native<std::filesystem::path>(param->as<std::filesystem::path>());
    } else {
      object->set_native<std::filesystem::path>(std::filesystem::path(param->as<std::string>()));
    }

    return nullptr;
  });

  /// @brief Convert the path to a string.
  /// @return A String.
  lavi::lang::path_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::move(interpreter->current_context->self->as<std::filesystem::path>().string()));
  });

  /// @brief Get the path as a string written in the code.
  /// @return A String between double quotes, with the special characters escaped.
  lavi::lang::path_class->instance_functions["inspect"] = std::make_shared<lavi::lang::function>("inspect", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::call(
      interpreter,
      "inspect",
      lavi::lang::api::to_object(interpreter, std::move(interpreter->current_context->self->as<std::filesystem::path>().string()))
    );
  });

  /// @brief Check if the path exists, as a file or as a directory.
  /// @return True if the path exists, false otherwise.
  lavi::lang::path_class->instance_functions["exists?"] = std::make_shared<lavi::lang::function>("exists?", [](lavi::lang::interpreter* interpreter) {
    std::filesystem::path& path = interpreter->current_context->self->as<std::filesystem::path>();

    if(std::filesystem::exists(path)) {
      return lavi::lang::api::to_object(interpreter, true);
    }

    return lavi::lang::api::to_object(interpreter, false);
  });

  /// @brief Append another path to this one. Changes the path.
  /// @param path A String. An absolute path replaces this one.
  /// @return The same path.
  lavi::lang::path_class->instance_functions["/="] = std::make_shared<lavi::lang::function>("/=", std::initializer_list<std::string>{"path"}, [](lavi::lang::interpreter* interpreter) {
    std::filesystem::path& path = interpreter->current_context->self->as<std::filesystem::path>();
    path /= interpreter->current_context->positional_params[0]->as<std::string>();

    return interpreter->current_context->self->shared_from_this();
  });

  /// @brief Check if the path is equal to another object. The files are not checked.
  /// @param path The object to compare. It can be of any class.
  /// @return True if it is a Path or a String with the same path, false otherwise.
  lavi::lang::path_class->instance_functions["=="] = std::make_shared<lavi::lang::function>("==", std::initializer_list<std::string>{"path"}, [](lavi::lang::interpreter* interpreter) {
    std::filesystem::path& path = interpreter->current_context->self->as<std::filesystem::path>();

    if(interpreter->current_context->positional_params[0]->klass == lavi::lang::path_class) {
      return lavi::lang::api::to_object(interpreter, path == interpreter->current_context->positional_params[0]->as<std::filesystem::path>());
    } else if(interpreter->current_context->positional_params[0]->klass == lavi::lang::string_class) {
      return lavi::lang::api::to_object(interpreter, path == interpreter->current_context->positional_params[0]->as<std::string>());
    }

    return lavi::lang::api::to_object(interpreter, false);
  });

  /// @brief Join two paths, without changing them.
  /// @param path A String. If it is absolute, the result is only this parameter.
  /// @return A new Path.
  lavi::lang::path_class->instance_functions["/"] = std::make_shared<lavi::lang::function>("/", std::initializer_list<std::string>{"path"}, [](lavi::lang::interpreter* interpreter) {
    std::filesystem::path path = interpreter->current_context->self->as<std::filesystem::path>() / interpreter->current_context->positional_params[0]->as<std::string>();
    
    return lavi::lang::object::create(interpreter, lavi::lang::path_class, std::move(path));
  });

  /// @brief Check if the path comes before another one in alphabetical order.
  /// @param path The Path to compare.
  /// @return True if this path comes first, false otherwise.
  /// @throws lavi::lang::exception A RuntimeError when the parameter is not a Path.
  lavi::lang::path_class->instance_functions["<"] = std::make_shared<lavi::lang::function>("<", std::initializer_list<std::string>{"path"}, [](lavi::lang::interpreter* interpreter) {
    if(interpreter->current_context->positional_params[0]->klass != lavi::lang::path_class) {
      throw lavi::lang::exception(
        interpreter,
        "Cannot compare Path with " + interpreter->current_context->positional_params[0]->klass->name,
        lavi::lang::runtime_error_class
      );
    }

    const std::filesystem::path& path = interpreter->current_context->self->as<std::filesystem::path>();
    const std::filesystem::path& other_path = interpreter->current_context->positional_params[0]->as<std::filesystem::path>();
    
    return lavi::lang::api::to_object(interpreter, path < other_path);
  });

  /// @brief Change the current directory of the program.
  /// @param path A String or a Path.
  /// @return null.
  /// @throws std::runtime_error When path is not a String or a Path, or when the
  /// directory can't be used.
  lavi::lang::path_class->functions["set_current"] = std::make_shared<lavi::lang::function>("set_current", std::initializer_list<std::string>{"path"}, [](lavi::lang::interpreter* interpreter) {
    std::filesystem::path path;
    std::shared_ptr<lavi::lang::object> path_object = interpreter->current_context->positional_params[0];

    if(path_object->klass == lavi::lang::string_class) {
      path = path_object->as<std::string>();
    } else if(path_object->klass == lavi::lang::path_class) {
      path = path_object->as<std::filesystem::path>();
    } else {
      throw std::runtime_error("invalid path");
    }

    std::filesystem::current_path(path);

    return nullptr;
  });
}