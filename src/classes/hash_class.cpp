#include "lavi/lang/lang.hpp"
#include "lavi/lang/api.hpp"
#include "lavi/lang/interpreter.hpp"
#include "lavi/lang/error.hpp"

// The strings are copied, because functions such as lower! change the object, and the key would not be found anymore.
static std::shared_ptr<lavi::lang::object> copy_key(const std::shared_ptr<lavi::lang::object>& key)
{
  if(key->klass == lavi::lang::string_class) {
    return key->native_copy();
  }

  return key;
}

void create_hash_class()
{
  lavi::lang::hash_class = lavi::lang::klass::create_builtin("Hash");

    /// @brief Check if the hash has any key.
    /// @return True if the hash is not empty, false otherwise.
    lavi::lang::hash_class->instance_functions["present?"] = std::make_shared<lavi::lang::function>("present?", [](lavi::lang::interpreter* interpreter) {
      const auto& value = interpreter->current_context->self->as<lavi::lang::hash>();

      if(value.empty()) {
        return lavi::lang::api::to_object(interpreter, false);
      }

      return lavi::lang::api::to_object(interpreter, true);
    });

    /// @brief Get the value of a key.
    /// @param key The key to look for. Its class must have the hash function.
    /// @return The value, or null when the key is not found.
    lavi::lang::hash_class->instance_functions["[]"] = std::make_shared<lavi::lang::function>("[]", std::initializer_list<std::string>{"key"}, [](lavi::lang::interpreter* interpreter) {
      std::shared_ptr<lavi::lang::object> key = interpreter->current_context->positional_params[0];

      auto& hash = interpreter->current_context->self->as<lavi::lang::hash>();

      auto obj = hash.get(key);

      return obj;
    });

    /// @brief Set the value of a key, replacing the old one if any.
    /// @param key The key. A String is copied.
    /// @param value The value. It is always copied.
    /// @return The copy of the value which is in the hash.
    lavi::lang::hash_class->instance_functions["[]="] = std::make_shared<lavi::lang::function>("[]=", std::initializer_list<std::string>{"key", "value"}, [](lavi::lang::interpreter* interpreter) {
      const auto& params = interpreter->current_context->positional_params;

      auto key = copy_key(params[0]);
      // A copy too, as in Array#push
      auto value = params[1]->native_copy();

      interpreter->current_context->self->as<lavi::lang::hash>().set(key, value);

      return value;
    });

    /// @brief Get the keys, in the order in which they were added.
    /// @return A new Array. The String keys are copied.
    lavi::lang::hash_class->instance_functions["keys"] = std::make_shared<lavi::lang::function>("keys", [](lavi::lang::interpreter* interpreter) {
      const auto& hash = interpreter->current_context->self->as<lavi::lang::hash>();

      std::vector<std::shared_ptr<lavi::lang::object>> keys;
      keys.reserve(hash.keys.size());

      for(const auto& key : hash.keys) {
        keys.push_back(copy_key(key));
      }

      return lavi::lang::api::to_object(interpreter, std::move(keys));
    });

    /// @brief Convert the hash to a string, such as {a: 1, b: "c"}.
    /// @return A String with to_string of each key and inspect of each value.
    lavi::lang::hash_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
      std::string result = "{";
      auto& hash = interpreter->current_context->self->as<lavi::lang::hash>();
      result.reserve(hash.keys.size() * 25);
      for(auto& key : hash.keys) {
        if(result.size() > 1) {
          result += ", ";
        }
        auto value = hash.get(key);
        result += lavi::lang::api::call(interpreter, "to_string", key)->as<std::string>();
        result += ": ";
        result += lavi::lang::api::call(interpreter, "inspect", value)->as<std::string>();
      }
      result += "}";
      return lavi::lang::api::to_object(interpreter, std::move(result));
    });
}