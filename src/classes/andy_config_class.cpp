#include "lavi/lang/lang.hpp"
#include "lavi/lang/interpreter.hpp"
#include "lavi/lang/extension.hpp"
#include "lavi/lang/config.hpp"
#include "lavi/lang/api.hpp"

#include <filesystem>

#ifndef _WIN32
#   include <cerrno>
#   include <system_error>

#   include <sys/stat.h>
#   include <unistd.h>
#endif

// The folder of the user in the temporary directory, where the projects are built.
static std::filesystem::path user_temp_directory()
{
#ifdef _WIN32
  // The temporary directory already belongs to the user
  return std::filesystem::temp_directory_path() / "lavi";
#else
  const auto directory = std::filesystem::temp_directory_path() / ("lavi-" + std::to_string(getuid()));

  if(mkdir(directory.c_str(), 0700) != 0 && errno != EEXIST) {
    throw std::system_error(errno, std::generic_category(), "Could not create " + directory.string());
  }

  // Everyone can write to the temporary directory. The libraries built here are loaded, so another user can't be able
  // to change them. lstat does not follow symbolic links.
  struct stat status;

  if(lstat(directory.c_str(), &status) != 0) {
    throw std::system_error(errno, std::generic_category(), directory.string());
  }

  if(!S_ISDIR(status.st_mode) || status.st_uid != getuid() || (status.st_mode & 0022) != 0) {
    throw std::runtime_error(directory.string() + " must be a folder which only the current user can change");
  }

  return directory;
#endif
}

void create_andy_config_class()
{
  lavi::lang::andy_config_class = lavi::lang::klass::create_builtin("AndyConfig");

  /// @brief Get the folder where the source code of Lavi is installed.
  /// @return A Path.
  lavi::lang::andy_config_class->functions["src_dir"]  = std::make_shared<lavi::lang::function>("src_dir", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::move(lavi::lang::config::src_dir()));
  });

  /// @brief Create the folder where a project is built and use it to import the
  /// extensions. It is in the temporary directory, because the folder of the project
  /// can be read-only.
  /// @param project A String with the path of the project, which must exist.
  /// @return A Path with the build folder.
  /// @throws std::runtime_error When the folder can't be created, or when other users
  /// can change it.
  lavi::lang::andy_config_class->functions["use_build_dir_of"] = std::make_shared<lavi::lang::function>("use_build_dir_of", std::initializer_list<std::string>{"project"}, [](lavi::lang::interpreter* interpreter) {
    const std::filesystem::path project = interpreter->current_context->positional_params[0]->as<std::string>();

    // The full path of the project is kept, so each project has its own folder
    interpreter->build_directory = user_temp_directory() / std::filesystem::canonical(project).relative_path();
    std::filesystem::create_directories(interpreter->build_directory);

    return lavi::lang::api::to_object(interpreter, interpreter->build_directory);
  });

  /// @brief Get the version of Lavi.
  /// @return A String.
  lavi::lang::andy_config_class->functions["version"]  = std::make_shared<lavi::lang::function>("version", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::string(lavi::lang::config::version));
  });

  /// @brief Get the build type of Lavi, such as Release.
  /// @return A String.
  lavi::lang::andy_config_class->functions["build"]    = std::make_shared<lavi::lang::function>("build", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::string(lavi::lang::config::build));
  });

  /// @brief Get the version of C++ used to build Lavi.
  /// @return A String.
  lavi::lang::andy_config_class->functions["cpp"]      = std::make_shared<lavi::lang::function>("cpp", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::string(lavi::lang::config::cpp));
  });

  /// @brief Get the C++ compiler used to build Lavi.
  /// @return A String.
  lavi::lang::andy_config_class->functions["compiler"] = std::make_shared<lavi::lang::function>("compiler", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::string(lavi::lang::config::compiler));
  });
}