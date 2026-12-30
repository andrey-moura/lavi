#include <filesystem>
#include <list>
#include <set>

#include "lavi/lang/api.hpp"
#include "lavi/lang/lang.hpp"
#include "lavi/lang/classes.hpp"

void create_directory_class()
{
  auto directory_class = lavi::lang::klass::create_builtin("Dir");

  /// @brief Create the object of a directory. Nothing is created on the disk.
  /// @param path A String with the path of the directory.
  directory_class->instance_functions["init"] = std::make_shared<lavi::lang::function>("init", std::initializer_list<std::string>{"path"}, [](lavi::lang::interpreter* interpreter) {
    auto object = interpreter->current_context->self;
    object->set_native<std::filesystem::path>(std::move(std::filesystem::path(interpreter->current_context->positional_params[0]->as<std::string>())));

    return nullptr;
  });

  /// @brief Convert the path of the directory to a string.
  /// @return A String.
  directory_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
    auto& object = interpreter->current_context->self;
    auto& path = object->as<std::filesystem::path>();

    return lavi::lang::api::to_object(interpreter, path.string());
  });

  /// @brief Get the path of the directory.
  /// @return A Path.
  directory_class->instance_functions["path"] = std::make_shared<lavi::lang::function>("path", [](lavi::lang::interpreter* interpreter) {
    auto& object = interpreter->current_context->self;
    auto& path = object->as<std::filesystem::path>();

    return lavi::lang::api::to_object(interpreter, path);
  });

  /// @brief Find the files which match a pattern, inside this directory.
  /// @param pattern A String with the parts separated by '/'. A part can be a name,
  /// '*' for any entry, '*' followed by the end of the name of a file, such as
  /// '*.lv', or '**' to search in the subdirectories.
  /// @return An Array of Path.
  directory_class->instance_functions["glob"] = std::make_shared<lavi::lang::function>("glob", std::initializer_list<std::string>{"pattern"}, [](lavi::lang::interpreter* interpreter) {
    std::filesystem::path& root_path = interpreter->current_context->self->as<std::filesystem::path>();
    const std::string& pattern = interpreter->current_context->positional_params[0]->as<std::string>();

    std::vector<std::shared_ptr<lavi::lang::object>> results;

    std::filesystem::path current_path = root_path;

    std::string_view pattern_view(pattern);

    std::vector<std::string_view> parts;
    parts.reserve(pattern_view.size() / 8); // average file name length is 8, so this is a good estimation

    while(pattern_view.size()) {
      size_t pos = pattern_view.find('/');

      if(pos == std::string_view::npos) {
        parts.push_back(pattern_view.substr(0, pattern_view.size()));
        break;
      } else {
        parts.push_back(pattern_view.substr(0, pos));
      }

      pattern_view.remove_prefix(pos + 1);
    }

    std::function<void()> recurse;
    std::string_view current_part;
    int current_part_index = 0;

    auto push_part = [&]() -> void {
      current_part_index++;
      if(current_part_index < parts.size()) {
        current_part = parts[current_part_index];
      }
    };

    auto pop_part = [&]() -> void {
      current_part_index--;
      if(current_part_index >= 0) {
        current_part = parts[current_part_index];
      }
    };

    recurse = [&]() -> void {
      if(current_part == "**") {
        push_part();

        // The files of the current folder are found by the next part
        if(current_part != "**" && current_part.starts_with('*')) {
          std::string_view filename_pattern = current_part;
          filename_pattern.remove_prefix(1); // remove the first character, which is a '*'

          // A symbolic link can point to a folder which contains it
          std::set<std::filesystem::path> visited = { std::filesystem::canonical(current_path) };

          std::filesystem::recursive_directory_iterator entries(
            current_path, std::filesystem::directory_options::follow_directory_symlink
          );

          for(auto it = std::filesystem::begin(entries); it != std::filesystem::end(entries); ++it) {
            if(it->is_directory()) {
              if(!visited.insert(std::filesystem::canonical(it->path())).second) {
                it.disable_recursion_pending();
              }
            } else if(it.depth() > 0 && it->is_regular_file() && it->path().filename().string().ends_with(filename_pattern)) {
              results.push_back(lavi::lang::api::to_object(interpreter, it->path()));
            }
          }
        }

        pop_part();
      } else if(current_part.starts_with('*')) {
        if(current_part == "*") {
          for(auto& entry : std::filesystem::directory_iterator(current_path)) {
            // if(entry.is_directory()) {
            //     current_path = entry.path();
            //     recurse();
            //     current_path = current_path.parent_path();
            // } else if(entry.is_regular_file() && current_part.starts_with('*')) {
              std::string_view filename_pattern = current_part;
              filename_pattern.remove_prefix(1); // remove the first character, which is a '*'

              if(entry.path().filename().string().ends_with(filename_pattern)) {
                results.push_back(lavi::lang::api::to_object(interpreter, std::move(entry.path())));
              }
            //}
          }
        } else {
          std::string_view filename_pattern = current_part;
          filename_pattern.remove_prefix(1); // remove the first character, which is a '*'
          for(auto& entry : std::filesystem::directory_iterator(current_path)) {
            if(entry.is_regular_file() && entry.path().filename().string().ends_with(filename_pattern)) {
              results.push_back(lavi::lang::api::to_object(interpreter, std::move(entry.path())));
            }
          }
        }
      } else {
        current_path /= current_part;
        if(std::filesystem::exists(current_path) && std::filesystem::is_regular_file(current_path)) {
          results.push_back(lavi::lang::api::to_object(interpreter, std::move(current_path)));
        }
        push_part();
      }
    };

    for(const auto& part : parts) {
      current_part = part;
      recurse();
    }

    return lavi::lang::api::to_object(interpreter, std::move(results));
  });

  /// @brief Check if a directory exists.
  /// @param path A String or a Path.
  /// @return True if the path exists and is a directory, false otherwise.
  /// @throws std::runtime_error When path is not a String or a Path.
  directory_class->functions["exists?"] = std::make_shared<lavi::lang::function>("exists?", std::initializer_list<std::string>{"path"}, [](lavi::lang::interpreter* interpreter) {
    std::filesystem::path path;
    std::shared_ptr<lavi::lang::object> path_object = interpreter->current_context->positional_params[0];
    if(path_object->klass == lavi::lang::string_class) {
      path = path_object->as<std::string>();
    } else if(path_object->klass == lavi::lang::path_class) {
      path = path_object->as<std::filesystem::path>();
    } else {
      throw std::runtime_error("invalid path");
    }
    if(std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
      return lavi::lang::api::to_object(interpreter, true);
    } else {
      return lavi::lang::api::to_object(interpreter, false);
    }
  });

  /// @brief Create a directory. The parent directory must exist.
  /// @param path A String or a Path.
  /// @return null.
  /// @throws std::runtime_error When path is not a String or a Path, or when the
  /// directory can't be created.
  directory_class->functions["create"] = std::make_shared<lavi::lang::function>("create", std::initializer_list<std::string>{"path"}, [](lavi::lang::interpreter* interpreter) {
    std::filesystem::path path;
    std::shared_ptr<lavi::lang::object> path_object = interpreter->current_context->positional_params[0];
    if(path_object->klass == lavi::lang::string_class) {
      path = path_object->as<std::string>();
    } else if(path_object->klass == lavi::lang::path_class) {
      path = path_object->as<std::filesystem::path>();
    } else {
      throw std::runtime_error("invalid path");
    }
    std::filesystem::create_directory(path);
    return nullptr;
  });

  /// @brief Get the home directory of the user, from the HOME environment variable.
  /// @return A Path.
  /// @throws std::runtime_error When HOME is empty.
  directory_class->functions["home"] = std::make_shared<lavi::lang::function>("home", [](lavi::lang::interpreter* interpreter) {
    std::filesystem::path path = std::filesystem::path(std::getenv("HOME"));
    if(path.empty()) {
      throw std::runtime_error("Unable to retrieve home directory");
    }
    return lavi::lang::api::to_object(interpreter, std::move(path));
  });

  /// @brief Get the current directory of the program.
  /// @return A Dir.
  /// @throws std::runtime_error When the directory can't be found.
  directory_class->functions["current"] = std::make_shared<lavi::lang::function>("current", [directory_class](lavi::lang::interpreter* interpreter) {
    std::filesystem::path path = std::filesystem::current_path();
    if(path.empty()) {
      throw std::runtime_error("Unable to retrieve current directory");
    }
    return lavi::lang::object::instantiate(interpreter, directory_class, std::move(path));
  });

  /// @brief Get the temporary directory of the system.
  /// @return A Dir.
  directory_class->functions["temp"] = std::make_shared<lavi::lang::function>("temp", [directory_class](lavi::lang::interpreter* interpreter) {
    std::filesystem::path path = std::filesystem::temp_directory_path();
    return lavi::lang::object::instantiate(interpreter, directory_class, std::move(path));
  });
}