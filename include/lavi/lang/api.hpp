#pragma once

#include "lavi/lang/int.hpp"
#include <filesystem>

#include "lavi/lang/export.hpp"
#include "lavi/lang/lang.hpp"
#include "lavi/lang/interpreter.hpp"
#include "lavi/lang/file.hpp"
#include "lavi/lang/config.hpp"
#include "lavi/lang/function.hpp"
#include "lavi/lang/exception.hpp"

namespace lavi
{
  namespace lang
  {
    class api
    {
    public:
      /// @brief Creates an API with its own interpreter, which is shared by the copies of the API.
      api()
        : m_owned_interpreter(std::make_shared<lavi::lang::interpreter>()),
          m_interpreter(m_owned_interpreter.get())
      {
      }
      /// @brief Creates an API which uses an existing interpreter.
      /// @param interpreter The interpreter. It is not owned, so it must live longer than the API.
      explicit api(lavi::lang::interpreter* interpreter)
        : m_interpreter(interpreter)
      {
      }
      /// @brief The interpreter used by the instance methods.
      lavi::lang::interpreter* interpreter() const
      {
        return m_interpreter;
      }
    public:
      /// @brief Executes the code in a file and return the result.
      /// @param path The path to the source code.
      /// @return Returns a shared pointer to the object.
      static std::shared_ptr<lavi::lang::object> evaluate(lavi::lang::interpreter* interpreter, std::filesystem::path path, int argc = 0, char** argv = nullptr);
      /// @brief Checks if the object responds to a function.
      /// @param interpreter The interpreter.
      /// @param object The object to check.
      /// @param function_name The function name to check.
      /// @return Returns true if the object responds to the function, false otherwise.
      LAVI_EXPORT_SYMBOL static bool responds_to(lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object> object, std::string_view function_name);
      /// @brief Call a function.
      /// @param interpreter The interpreter.
      /// @param function_name The function name.
      /// @return Returns a shared pointer to the object.
      static std::shared_ptr<lavi::lang::object> call(
        lavi::lang::interpreter* interpreter,
        std::string_view function_name,
        std::initializer_list<std::shared_ptr<lavi::lang::object>> positional_params = {},
        std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params = {}
      );
      /// @brief Call a function.
      /// @param interpreter The interpreter.
      /// @param object The object.
      /// @param function_name The function name.
      /// @param block The block given to the function.
      /// @return Returns a shared pointer to the object.
      LAVI_EXPORT_SYMBOL static std::shared_ptr<lavi::lang::object> call(
        lavi::lang::interpreter* interpreter,
        std::string_view function_name,
        std::shared_ptr<lavi::lang::object> object,
        std::vector<std::shared_ptr<lavi::lang::object>> positional_params = {},
        std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params = {},
        lavi::lang::native_block block = nullptr
      );

      /// @brief Yield a value to the caller block.
      /// @param interpreter The interpreter.
      /// @param value The value to yield.
      /// @return Returns the value sent by the caller block.
      static std::shared_ptr<lavi::lang::object> yield(lavi::lang::interpreter* interpreter, std::vector<std::shared_ptr<lavi::lang::object>> position_params = {}, std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params = {});
      /// @brief Cast the object to a C++ type.
      /// @tparam T The C++ type to cast to. Supported types: bool (only true and false are accepted) and std::string.
      /// @param interpreter The interpreter.
      /// @param object The object to cast.
      /// @return Returns the value of the object as T.
      /// @throws lavi::lang::exception A TypeError when the object cannot be cast to T.
      template<typename T>
      static T cast(lavi::lang::interpreter* interpreter, const std::shared_ptr<lavi::lang::object>& object)
      {
        if constexpr(std::is_same_v<T, bool>) {
          if(object->klass == lavi::lang::true_class) {
            return true;
          }

          if(object->klass == lavi::lang::false_class) {
            return false;
          }

          throw lavi::lang::exception(
            interpreter,
            "Cannot cast object of class '" + std::string(object->klass->name) + "' to bool",
            lavi::lang::type_error_class
          );
        } else if constexpr(std::is_same_v<T, std::string>) {
          if(object->klass == lavi::lang::string_class) {
            return object->as<std::string>();
          }

          if (lavi::lang::api::responds_to(interpreter, object, "to_string")) {
            auto object_as_string = lavi::lang::api::call(interpreter, "to_string", object);

            return object_as_string->as<std::string>();
          }
        } else {
          throw lavi::lang::exception(
            interpreter,
            "Unsupported type for cast: " + std::string(typeid(T).name()),
            lavi::lang::runtime_error_class
          );
        }
      }
      /// @brief Creates the object with a value and automatically determines the class.
      /// @tparam T The type of the value.
      /// @param interpreter The interpreter.
      /// @param value The value.
      /// @return Returns a shared pointer to the object.
      template<typename T>
      static std::shared_ptr<lavi::lang::object> to_object(lavi::lang::interpreter* interpreter, T value)
      {
        if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool> && !std::is_same_v<T, char>) {
          // An Integer always stores an int_t
          auto obj = lavi::lang::object::instantiate(interpreter, lavi::lang::integer_class, static_cast<lavi::lang::int_t>(value));
          return obj;
        } else if constexpr(std::is_same_v<T, std::string>) {
          auto obj = lavi::lang::object::instantiate(interpreter, lavi::lang::string_class, std::move(value));
          return obj;
        } else if constexpr(std::is_same_v<T, double>) {
          auto obj = lavi::lang::object::instantiate(interpreter, lavi::lang::double_class, value);
          return obj;
        } else if constexpr(std::is_same_v<T, float>) {
          auto obj = lavi::lang::object::instantiate(interpreter, lavi::lang::float_class, value);
          return obj;
        } else if constexpr(std::is_same_v<T, std::vector<std::shared_ptr<lavi::lang::object>>>) {
          auto obj = lavi::lang::object::instantiate(interpreter, lavi::lang::array_class, std::move(value));
          return obj;
        } else if constexpr(std::is_same_v<T, lavi::lang::hash>) {
          auto obj = lavi::lang::object::instantiate(interpreter, lavi::lang::hash_class, std::move(value));
          return obj;
        } else if constexpr(std::is_same_v<T, std::map<std::string, std::shared_ptr<lavi::lang::object>>> ||
                            std::is_same_v<T, std::map<std::string_view, std::shared_ptr<lavi::lang::object>>> ||
                            std::is_same_v<T, std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>>>
                        ) {
          lavi::lang::hash hash(interpreter);
          for(auto& [key, val] : value) {
            hash.set(to_object(interpreter, key), std::move(val));
          }
          auto obj = lavi::lang::object::instantiate(interpreter, lavi::lang::hash_class, std::move(hash));
          return obj;
        } else if constexpr(std::is_same_v<T, const char*> || std::is_same_v<T, char*> || std::is_same_v<T, std::string_view>) {
          return to_object(interpreter, std::string(value));
        }
        else if constexpr(std::is_same_v<T, std::shared_ptr<lavi::lang::klass>>) {
          return lavi::lang::object::instantiate(interpreter, lavi::lang::class_class, std::move(value));
        } else if constexpr(std::is_same_v<T, bool>) {
          if(value) {
            return lavi::lang::object::instantiate(interpreter, lavi::lang::true_class);
          } else {
            return lavi::lang::object::instantiate(interpreter, lavi::lang::false_class);
          }
        } else if constexpr(std::is_same_v<T, std::shared_ptr<lavi::lang::function>>) {
          auto function_object = lavi::lang::object::instantiate(
            interpreter,
            lavi::lang::function_class,
            std::move(value)
          );
          return function_object;
        } else if constexpr(std::is_same_v<T, std::filesystem::path>) {
          auto obj = lavi::lang::object::create(interpreter, lavi::lang::path_class, std::move(value));
          obj->initialize(interpreter);
          return obj;
        } else if constexpr(std::is_same_v<T, std::vector<std::string_view>>) {
          std::vector<std::shared_ptr<lavi::lang::object>> arr;
          for(auto& str : value) {
            arr.push_back(to_object(interpreter, str));
          }
          auto obj = lavi::lang::object::instantiate(interpreter, lavi::lang::array_class, std::move(arr));
          return obj;
        } else if constexpr(std::is_same_v<T, std::nullptr_t>) {
          return lavi::lang::object::instantiate(interpreter, lavi::lang::null_class);
        }
        else if constexpr(std::is_same_v<T, lavi::lang::file>) {
          auto obj = lavi::lang::object::instantiate(interpreter, lavi::lang::file_class, std::move(value));
          return obj;
        }
        else {
          throw std::runtime_error("Unsupported type for to_object: " + std::string(typeid(T).name()));
        }
      }
      /// @brief Creates a new object of a class with the given parameters.
      /// @param interpreter The interpreter.
      /// @param klass The class of the object.
      /// @param positional_params The positional parameters to pass to the constructor.
      /// @return Returns a shared pointer to the object.
      static std::shared_ptr<lavi::lang::object> new_object(
        lavi::lang::interpreter* interpreter,
        std::shared_ptr<lavi::lang::klass> klass,
        std::vector<std::shared_ptr<lavi::lang::object>> positional_params = {},
        std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params = {}
      );
      /// @brief Checks if the object is truthy (not null and not false).
      /// @param interpreter The interpreter.
      /// @param obj The object to check.
      /// @return Returns true if the object is truthy, false otherwise.
      static bool is_truthy(lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object> obj);
      /// @brief Determinates if the object is an instance of the class or one of its subclasses.
      /// @param interpreter The interpreter
      /// @param obj The object to check.
      /// @param klass The class to check.
      /// @return Returns true if the object is an instance of the class or one of its subclasses, false otherwise.
      static bool is_a(lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object> obj, std::shared_ptr<lavi::lang::klass> klass);
      /// @brief Load the source code without executing it.
      /// @param interpreter The interpreter.
      /// @param path_or_key The path or unique key to the source code.
      /// @param source_code The code to be executed.
      static lavi::lang::parser::ast_node& load(
        lavi::lang::interpreter* interpreter,
        std::string path_or_key,
        std::string source_code
      );
      /// @brief Declare a variable in the current context, as var does. It is global when no function is being executed. If it already exists, its value is replaced.
      /// @param interpreter The interpreter.
      /// @param name The name of the variable.
      /// @param object The object, which is not copied. A null pointer declares the variable as null.
      LAVI_EXPORT_SYMBOL static void declare(
        lavi::lang::interpreter* interpreter,
        std::string_view name,
        std::shared_ptr<lavi::lang::object> object
      );
      /// @brief Declare a variable in the current context, as var does. It is global when no function is being executed. If it already exists, its value is replaced.
      /// @tparam T The type of the value.
      /// @param interpreter The interpreter.
      /// @param name The name of the variable.
      /// @param value The value, which is converted with to_object.
      template<typename T>
      static void declare(lavi::lang::interpreter* interpreter, std::string_view name, T value)
      {
        declare(interpreter, name, to_object(interpreter, std::move(value)));
      }
    public:
      // The instance methods call the static ones with the interpreter of the API

      /// @copydoc evaluate
      std::shared_ptr<lavi::lang::object> evaluate(std::filesystem::path path, int argc = 0, char** argv = nullptr) const
      {
        return evaluate(m_interpreter, std::move(path), argc, argv);
      }
      /// @copydoc responds_to
      bool responds_to(std::shared_ptr<lavi::lang::object> object, std::string_view function_name) const
      {
        return responds_to(m_interpreter, std::move(object), function_name);
      }
      /// @copydoc call
      std::shared_ptr<lavi::lang::object> call(
        std::string_view function_name,
        std::initializer_list<std::shared_ptr<lavi::lang::object>> positional_params = {},
        std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params = {}
      ) const
      {
        return call(m_interpreter, function_name, positional_params, std::move(named_params));
      }
      /// @copydoc call
      std::shared_ptr<lavi::lang::object> call(
        std::string_view function_name,
        std::shared_ptr<lavi::lang::object> object,
        std::vector<std::shared_ptr<lavi::lang::object>> positional_params = {},
        std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params = {},
        lavi::lang::native_block block = nullptr
      ) const
      {
        return call(
          m_interpreter,
          function_name,
          std::move(object),
          std::move(positional_params),
          std::move(named_params),
          std::move(block)
        );
      }
      /// @copydoc yield
      std::shared_ptr<lavi::lang::object> yield(
        std::vector<std::shared_ptr<lavi::lang::object>> position_params = {},
        std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params = {}
      ) const
      {
        return yield(m_interpreter, std::move(position_params), std::move(named_params));
      }
      /// @copydoc cast
      template<typename T>
      T cast(const std::shared_ptr<lavi::lang::object>& object) const
      {
        return cast<T>(m_interpreter, object);
      }
      /// @copydoc to_object
      template<typename T>
      std::shared_ptr<lavi::lang::object> to_object(T value) const
      {
        return to_object(m_interpreter, std::move(value));
      }
      /// @copydoc new_object
      std::shared_ptr<lavi::lang::object> new_object(
        std::shared_ptr<lavi::lang::klass> klass,
        std::vector<std::shared_ptr<lavi::lang::object>> positional_params = {},
        std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params = {}
      ) const
      {
        return new_object(m_interpreter, std::move(klass), std::move(positional_params), std::move(named_params));
      }
      /// @copydoc is_truthy
      bool is_truthy(std::shared_ptr<lavi::lang::object> obj) const
      {
        return is_truthy(m_interpreter, std::move(obj));
      }
      /// @copydoc is_a
      bool is_a(std::shared_ptr<lavi::lang::object> obj, std::shared_ptr<lavi::lang::klass> klass) const
      {
        return is_a(m_interpreter, std::move(obj), std::move(klass));
      }
      /// @copydoc load
      lavi::lang::parser::ast_node& load(std::string path_or_key, std::string source_code) const
      {
        return load(m_interpreter, std::move(path_or_key), std::move(source_code));
      }
      /// @copydoc declare
      void declare(std::string_view name, std::shared_ptr<lavi::lang::object> object) const
      {
        declare(m_interpreter, name, std::move(object));
      }
      /// @copydoc declare
      template<typename T>
      void declare(std::string_view name, T value) const
      {
        declare(m_interpreter, name, std::move(value));
      }
    private:
      // Null when the interpreter was given to the API
      std::shared_ptr<lavi::lang::interpreter> m_owned_interpreter;
      lavi::lang::interpreter* m_interpreter;
    };
  };
};