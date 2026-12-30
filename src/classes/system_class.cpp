#include "lavi/lang/lang.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/extension.hpp"
#include "lavi/lang/api.hpp"

void create_system_class()
{
  /// @brief Information about the operating system.
  lavi::lang::system_class = lavi::lang::klass::create_builtin("System");
  
  /// @brief Get the name of the operating system.
  /// @return The String "Windows", "Linux" or "WebAssembly".
  /// @throws std::runtime_error When the operating system is not supported.
  lavi::lang::system_class->define_function("OS", [](lavi::lang::interpreter* interpreter) {
    std::string_view current_os_name;
    #ifdef _WIN32
      current_os_name = "Windows";
    #elif __linux__
      current_os_name = "Linux";
    #elif __wasm__
      current_os_name = "WebAssembly";
    #else
      throw std::runtime_error("unsupported OS");
    #endif
    return lavi::lang::api::to_object(interpreter, std::move(std::string(current_os_name)));
  });

  /// @brief Check if the program is running on Windows.
  /// @return True on Windows, false otherwise.
  lavi::lang::system_class->define_function("windows?", [](lavi::lang::interpreter* interpreter) {
#ifdef _WIN32
    return lavi::lang::api::to_object(interpreter, true);
#else
    return lavi::lang::api::to_object(interpreter, false);
#endif
  });

  /// @brief Check if the program is running on Linux.
  /// @return True on Linux, false otherwise.
  lavi::lang::system_class->define_function("linux?", [](lavi::lang::interpreter* interpreter) {
#ifdef __linux__
    return lavi::lang::api::to_object(interpreter, true);
#else
  return lavi::lang::api::to_object(interpreter, false);
#endif
  });

  /// @brief Check if the program is running on WebAssembly.
  /// @return True on WebAssembly, false otherwise.
  lavi::lang::system_class->define_function("web_assembly?", [](lavi::lang::interpreter* interpreter) {
#ifdef __wasm__
    return lavi::lang::api::to_object(interpreter, true);
#else
  return lavi::lang::api::to_object(interpreter, false);
#endif
  });
}