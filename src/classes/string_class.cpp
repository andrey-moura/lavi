#include <cerrno>
#include <cstdlib>
#include "lavi/lang/lang.hpp"
#include "lavi/lang/interpreter.hpp"
#include "lavi/lang/api.hpp"
#include "lavi/lang/exception.hpp"

static bool utf8_is_multibyte_character_continuation(const char& c)
{
  return ((uint8_t)c & 0b11000000) == 0b10000000;
}

void create_string_class()
{
  lavi::lang::string_class = lavi::lang::klass::create_builtin("String");

  /// @brief Get the string as it is written in the code.
  /// @return A String between double quotes, with the special characters escaped.
  lavi::lang::string_class->instance_functions["inspect"] = std::make_shared<lavi::lang::function>("inspect", [](lavi::lang::interpreter* interpreter) {
    const std::string& value = interpreter->current_context->self->as<std::string>();
    std::string result = "\"";
    result.reserve(value.size() + (value.size() / 2) + 2); // Reserve some extra space for escaped characters
    for(char c : value) {
      switch(c) {
        case '\n': result += "\\n"; break;
        case '\t': result += "\\t"; break;
        case '\r': result += "\\r"; break;
        case '\\': result += "\\\\"; break;
        case '\"': result += "\\\""; break;
        default: result += c; break;
      }
    }
    result += "\"";
    return lavi::lang::api::to_object(interpreter, std::move(result));
  });

  /// @brief Calculate the hash of the string, used to find it as a key of a Hash.
  /// @return An Integer. Equal strings have the same hash.
  lavi::lang::string_class->instance_functions["hash"] = std::make_shared<lavi::lang::function>("hash", [](lavi::lang::interpreter* interpreter) {
    const std::string& value = interpreter->current_context->self->as<std::string>();
    size_t hash_value = std::hash<std::string>{}(value);
    return lavi::lang::api::to_object(interpreter, hash_value);
  });

  /// @brief Repeat the string.
  /// @param what An Integer with the number of repetitions.
  /// @return A new String. It is empty when the number is zero or negative.
  /// @throws std::runtime_error When the parameter is not an Integer.
  lavi::lang::string_class->instance_functions["*"] = std::make_shared<lavi::lang::function>("*", std::initializer_list<std::string>{"what"}, [](lavi::lang::interpreter* interpreter) {
    const std::string& value = interpreter->current_context->self->as<std::string>();
    const auto& params = interpreter->current_context->positional_params;
    std::string result;

    if(params[0]->klass != lavi::lang::integer_class) {
      throw std::runtime_error("undefined operator * (" + std::string(interpreter->current_context->self->klass->name) + ", " + std::string(params[0]->klass->name) + ")");
    }
 
    lavi::lang::int_t times = params[0]->as<lavi::lang::int_t>();

    for(lavi::lang::int_t i = 0; i < times; i++) {
      result += value;
    }

    return lavi::lang::api::to_object(interpreter, result);
  });

  /// @brief Get the byte at a position.
  /// @param what An Integer with the position in bytes, starting at 0.
  /// @return A String with one byte, or null when the position is out of range.
  /// @throws std::runtime_error When the parameter is not an Integer.
  lavi::lang::string_class->instance_functions["[]"] = std::make_shared<lavi::lang::function>("[]", std::initializer_list<std::string>{"what"}, [](lavi::lang::interpreter* interpreter) {
    const std::string& value = interpreter->current_context->self->as<std::string>();
    const auto& params = interpreter->current_context->positional_params;

    if(params[0]->klass != lavi::lang::integer_class) {
      throw std::runtime_error("undefined operator [] (" + std::string(interpreter->current_context->self->klass->name) + ", " + std::string(params[0]->klass->name) + ")");
    }

    lavi::lang::int_t index = params[0]->as<lavi::lang::int_t>();

    if(index < 0 || (size_t)index >= value.size()) {
      return lavi::lang::api::to_object(interpreter, nullptr);
    }

    return lavi::lang::api::to_object(interpreter, std::move(std::string(1, value[index])));
  });

  /// @brief Append another string to this one. Changes the string.
  /// @param what The String to append.
  /// @return The same string.
  lavi::lang::string_class->instance_functions["+="] = std::make_shared<lavi::lang::function>("+=", std::initializer_list<std::string>{"what"}, [](lavi::lang::interpreter* interpreter) {
    std::string& value = interpreter->current_context->self->as<std::string>();
    const auto& params = interpreter->current_context->positional_params;
    value += params[0]->as<std::string>();
    return interpreter->current_context->self; 
  });

    /// @brief Check if the string has any content.
    /// @return True if the string is not empty, false otherwise.
    lavi::lang::string_class->instance_functions["present?"] = std::make_shared<lavi::lang::function>("present?", [](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();

      if(value.empty()) {
        return lavi::lang::api::to_object(interpreter, false);
      }

      return lavi::lang::api::to_object(interpreter, true);
    });

    /// @brief Get a copy of the string.
    /// @return A new String with the same content.
    lavi::lang::string_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();
      return lavi::lang::api::to_object(interpreter, value);
    });

    /// @brief Find the first occurrence of another string.
    /// @param what The String to find.
    /// @param start Named. The position in bytes where the search starts. The default
    /// is 0.
    /// @return The position in bytes, or -1 when it is not found or when start is out
    /// of range.
    lavi::lang::string_class->instance_functions["find"] = std::make_shared<lavi::lang::function>("find", std::initializer_list<std::string>{"what", "start: 0"}, [](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();
      const auto& params = interpreter->current_context->positional_params;
      const std::string& what = params[0]->as<std::string>();
      lavi::lang::int_t start = interpreter->current_context->named_params["start"]->as<lavi::lang::int_t>();

      if(start < 0 || (size_t)start > value.size()) {
        return lavi::lang::api::to_object(interpreter, -1);
      }

      size_t pos = value.find(what, start);

      if(pos == std::string::npos) {
        return lavi::lang::api::to_object(interpreter, -1);
      }

      return lavi::lang::api::to_object(interpreter, pos);
    });

    /// @brief Get a part of the string, without changing it.
    /// @param start The position in bytes of the first byte.
    /// @param size The maximum number of bytes.
    /// @return A new String with the part.
    /// @throws std::out_of_range When start is greater than the size in bytes.
    lavi::lang::string_class->instance_functions["slice"] = std::make_shared<lavi::lang::function>("substring", std::initializer_list<std::string>{"start", "size"}, [](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();
      const auto& params = interpreter->current_context->positional_params;
      size_t start = params[0]->as<lavi::lang::int_t>();
      size_t size = params[1]->as<lavi::lang::int_t>();

      return lavi::lang::api::to_object(interpreter, value.substr(start, size));
    });

    /// @brief Remove a part of the string and return it. Changes the string.
    /// @param start The position in bytes of the first byte.
    /// @param size The maximum number of bytes.
    /// @return A new String with the removed part.
    /// @throws std::out_of_range When start is greater than the size in bytes.
    lavi::lang::string_class->instance_functions["slice!"] = std::make_shared<lavi::lang::function>("slice!", std::initializer_list<std::string>{"start", "size"}, [](lavi::lang::interpreter* interpreter) {
      std::string& value = interpreter->current_context->self->as<std::string>();
      const auto& params = interpreter->current_context->positional_params;
      size_t start = params[0]->as<lavi::lang::int_t>();
      size_t size = params[1]->as<lavi::lang::int_t>();

      auto copy = value.substr(start, size);

      value.erase(start, size);

      return lavi::lang::api::to_object(interpreter, std::move(copy));
    });

    /// @brief Split the string at each occurrence of a delimiter.
    /// @param delimiter The String which separates the parts. It must not be empty.
    /// @return An Array of String, without the delimiters. An empty part at the end is
    /// not included.
    lavi::lang::string_class->instance_functions["split"] = std::make_shared<lavi::lang::function>("split", std::initializer_list<std::string>{"delimiter"}, [](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();
      const auto& params = interpreter->current_context->positional_params;
      const std::string& delimiter = params[0]->as<std::string>();

      std::vector<std::shared_ptr<lavi::lang::object>> result;
      result.reserve(value.size() / 8); // Reserve some space for the result vector

      std::string_view value_view(value);

      const char* start = value_view.data();
      const char* end = start;

      while(value_view.size()) {
        // First we find the first character that is the first character of the delimiter
        while(value_view.size() && value_view.front() != delimiter.front()) {
          end++;
          value_view.remove_prefix(1);
        }

        if(!value_view.size()) {
          break;
        }

        if(value_view.starts_with(delimiter)) {
          std::string substring(start, end);
          result.push_back(lavi::lang::api::to_object(interpreter, std::move(substring)));
          value_view.remove_prefix(delimiter.size());
          start = value_view.data();
          end = start;
        } else {
          end++;
          value_view.remove_prefix(1);
        }
      }

      // Push the last substring if any
      if(start != end) {
        std::string substring(start, end);
        result.push_back(lavi::lang::api::to_object(interpreter, std::move(substring)));
      }

      return lavi::lang::api::to_object(interpreter, std::move(result));
    });

    /// @brief Convert the string to lower case, byte by byte. Changes the string.
    /// @return null.
    lavi::lang::string_class->instance_functions["lower!"] = std::make_shared<lavi::lang::function>("to_lower_case!", [](lavi::lang::interpreter* interpreter) {
      std::string& value = interpreter->current_context->self->as<std::string>();

      for(char & c : value) {
        c = std::tolower(c);
      }

      return nullptr;
    });

    /// @brief Get the string in lower case, converted byte by byte.
    /// @return A new String.
    lavi::lang::string_class->instance_functions["lower"] = std::make_shared<lavi::lang::function>("to_lower_case!", [](lavi::lang::interpreter* interpreter) {
      std::string value = interpreter->current_context->self->as<std::string>();

      for(char & c : value) {
        c = std::tolower(c);
      }

      return lavi::lang::api::to_object(interpreter, value);
    });

    /// @brief Convert the string to upper case, byte by byte. Changes the string.
    /// @return null.
    lavi::lang::string_class->instance_functions["upper!"] = std::make_shared<lavi::lang::function>("upper!", [](lavi::lang::interpreter* interpreter) {
      std::string& value = interpreter->current_context->self->as<std::string>();

      for(char & c : value) {
        c = std::toupper(c);
      }

      return nullptr;
    });

    /// @brief Get the string in upper case, converted byte by byte.
    /// @return A new String.
    lavi::lang::string_class->instance_functions["upper"] = std::make_shared<lavi::lang::function>("upper", [](lavi::lang::interpreter* interpreter) {
      std::string value = interpreter->current_context->self->as<std::string>();

      for(char & c : value) {
        c = std::toupper(c);
      }

      return lavi::lang::api::to_object(interpreter, value);
    });

    /// @brief Get the string without the whitespace at the start and at the end.
    /// @return A new String.
    lavi::lang::string_class->instance_functions["strip"] = std::make_shared<lavi::lang::function>("strip", [](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();
      std::string result;
      result.reserve(value.size());

      std::string_view value_view(value);

      while(value_view.size() && std::isspace(value_view.front())) {
        value_view.remove_prefix(1);
      }

      while(value_view.size() && std::isspace(value_view.back())) {
        value_view.remove_suffix(1);
      }

      result = std::string(value_view);

      return lavi::lang::api::to_object(interpreter, std::move(result));
    });

    /// @brief Convert the string to an Integer, in base 10.
    /// @return An Integer, or null when the string has anything other than digits. A
    /// sign is not accepted.
    /// @throws lavi::lang::exception A RuntimeError when the number does not fit in an
    /// Integer.
    lavi::lang::string_class->instance_functions["to_integer"] = std::make_shared<lavi::lang::function>("to_integer", [](lavi::lang::interpreter* interpreter) {
      std::string value = interpreter->current_context->self->as<std::string>();

      if(value.empty()) return lavi::lang::api::to_object(interpreter, nullptr);

      if(!isdigit(value[0])) return lavi::lang::api::to_object(interpreter, nullptr);

      errno = 0;
      char* end = nullptr;
      lavi::lang::int_t result = std::strtoll(value.c_str(), &end, 10);

      if(errno == ERANGE) {
        throw lavi::lang::exception(interpreter, "'" + value + "' is out of the range of Integer", lavi::lang::runtime_error_class);
      }

      if(end != value.c_str() + value.size()) return lavi::lang::api::to_object(interpreter, nullptr);

      return lavi::lang::api::to_object(interpreter, result);
    });

    /// @brief Remove a part of the string. Changes the string.
    /// @param start The position in bytes of the first byte.
    /// @param size The maximum number of bytes.
    /// @return null.
    /// @throws std::out_of_range When start is greater than the size in bytes.
    lavi::lang::string_class->instance_functions["erase!"] = std::make_shared<lavi::lang::function>("erase!", std::initializer_list<std::string>{"start", "size"}, [](lavi::lang::interpreter* interpreter) {
      std::string& value = interpreter->current_context->self->as<std::string>();
      const auto& params = interpreter->current_context->positional_params;
      size_t start = params[0]->as<lavi::lang::int_t>();
      size_t size = params[1]->as<lavi::lang::int_t>();

      value.erase(start, size);

      return nullptr;
    });

  /// @brief Check if the string starts with another one.
  /// @param what The String to look for.
  /// @return True if the string starts with it, false otherwise.
  lavi::lang::string_class->instance_functions["starts_with?"] = std::make_shared<lavi::lang::function>("starts_with?", std::initializer_list<std::string>{"what"}, [](lavi::lang::interpreter* interpreter) {
    std::string& value = interpreter->current_context->self->as<std::string>();
    const std::string& what = interpreter->current_context->positional_params[0]->as<std::string>();

    bool starts = value.starts_with(what);

    return lavi::lang::api::to_object(interpreter, starts);
  });

  /// @brief Check if the string ends with another one.
  /// @param what The String to look for.
  /// @return True if the string ends with it, false otherwise.
  lavi::lang::string_class->instance_functions["ends_with?"] = std::make_shared<lavi::lang::function>("ends_with?", std::initializer_list<std::string>{"what"}, [](lavi::lang::interpreter* interpreter) {
    std::string& value = interpreter->current_context->self->as<std::string>();
    const std::string& what = interpreter->current_context->positional_params[0]->as<std::string>();

    bool ends = value.ends_with(what);

    return lavi::lang::api::to_object(interpreter, ends);
  });

    /// @brief Check if the string is equal to another object.
    /// @param other The object to compare. It can be of any class.
    /// @return True if it is a String with the same content, false otherwise.
    lavi::lang::string_class->instance_functions["=="] = std::make_shared<lavi::lang::function>("==", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
      // A string is never equal to an object of other class, such as null
      if(interpreter->current_context->positional_params[0]->klass != lavi::lang::string_class) {
        return lavi::lang::api::to_object(interpreter, false);
      }

      const std::string& value = interpreter->current_context->self->as<std::string>();
      const std::string& other = interpreter->current_context->positional_params[0]->as<std::string>();

      return lavi::lang::api::to_object(interpreter, value == other);
    });

    /// @brief Check if the string is different from another object.
    /// @param other The object to compare. It can be of any class.
    /// @return False if it is a String with the same content, true otherwise.
    lavi::lang::string_class->instance_functions["!="] = std::make_shared<lavi::lang::function>("!=", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
      if(interpreter->current_context->positional_params[0]->klass != lavi::lang::string_class) {
        return lavi::lang::api::to_object(interpreter, true);
      }

      const std::string& value = interpreter->current_context->self->as<std::string>();
      const std::string& other = interpreter->current_context->positional_params[0]->as<std::string>();

      if(value != other) {
        return lavi::lang::api::to_object(interpreter, true);
      }

      return lavi::lang::api::to_object(interpreter, false);
    });

    /// @brief Join two strings, without changing them.
    /// @param other The String to put after this one.
    /// @return A new String.
    lavi::lang::string_class->instance_functions["+"] = std::make_shared<lavi::lang::function>("+", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();
      const std::string& other = interpreter->current_context->positional_params[0]->as<std::string>();

      return lavi::lang::api::to_object(interpreter, value + other);
    });

    /// @brief Check if the string comes before another one, comparing the bytes.
    /// @param other The String to compare.
    /// @return True if this string comes first, false otherwise.
    /// @throws lavi::lang::exception A RuntimeError when other is not a String.
    lavi::lang::string_class->instance_functions["<"] = std::make_shared<lavi::lang::function>("<", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
      if(interpreter->current_context->positional_params[0]->klass != lavi::lang::string_class) {
        throw lavi::lang::exception(
          interpreter,
          "Cannot compare String with " + interpreter->current_context->positional_params[0]->klass->name,
          lavi::lang::runtime_error_class
        );
      }
      const std::string& value = interpreter->current_context->self->as<std::string>();
      const std::string& other = interpreter->current_context->positional_params[0]->as<std::string>();

      return lavi::lang::api::to_object(interpreter, value < other);
    });

    /// @brief Count the UTF-8 characters of the string, and not the bytes.
    /// @return An Integer with the number of characters.
    lavi::lang::string_class->instance_functions["size"] = std::make_shared<lavi::lang::function>("size", [](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();

      int size = 0;

      for(char c : value) {
        if(utf8_is_multibyte_character_continuation(c)) {
          continue;
        }

        size++;
      }

      return lavi::lang::api::to_object(interpreter, size);
    });

    /// @brief Check if the string has no content.
    /// @return True if the string is empty, false otherwise.
    lavi::lang::string_class->instance_functions["empty?"] = std::make_shared<lavi::lang::function>("empty?", [](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();

      return lavi::lang::api::to_object(interpreter, value.empty());
    });

    /// @brief Check if the string contains another one.
    /// @param other The String to look for.
    /// @return True if it is found, false otherwise.
    lavi::lang::string_class->instance_functions["include?"] = std::make_shared<lavi::lang::function>("include?", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();
      const std::string& other = interpreter->current_context->positional_params[0]->as<std::string>();

      if(value.find(other) != std::string::npos) {
        return lavi::lang::api::to_object(interpreter, true);
      }

      return lavi::lang::api::to_object(interpreter, false);
    });

    /// @brief Convert the first byte to upper case. Changes the string.
    /// @return null.
    lavi::lang::string_class->instance_functions["capitalize!"] = std::make_shared<lavi::lang::function>("capitalize!", [](lavi::lang::interpreter* interpreter) {
      std::string& value = interpreter->current_context->self->as<std::string>();

      if(!value.empty()) {
        value[0] = std::toupper(value[0]);
      }

      return nullptr;
    });

  /// @brief Get the first byte of the string.
  /// @return A String with one byte, or null when the string is empty.
  lavi::lang::string_class->instance_functions["front"] = std::make_shared<lavi::lang::function>("front", [](lavi::lang::interpreter* interpreter) {
    const std::string& value = interpreter->current_context->self->as<std::string>();

    if(value.empty()) {
      return lavi::lang::api::to_object(interpreter, nullptr);
    }

    std::string result;
    result.push_back(value.front());

    return lavi::lang::api::to_object(interpreter, result);
  });

  /// @brief Remove the first byte of the string, if any. Changes the string.
  /// @return null.
  lavi::lang::string_class->instance_functions["pop_front"] = std::make_shared<lavi::lang::function>("pop_front", [](lavi::lang::interpreter* interpreter) {
    std::string& value = interpreter->current_context->self->as<std::string>();

    if(!value.empty()) {
      value.erase(value.begin());
    }

    return nullptr;
  });

  // Character class predicates. They return true when the string is not empty and every character belongs to the class.
  auto add_character_class_predicate = [](const char* name, int(*predicate)(int)) {
    lavi::lang::string_class->instance_functions[name] = std::make_shared<lavi::lang::function>(name, [predicate](lavi::lang::interpreter* interpreter) {
      const std::string& value = interpreter->current_context->self->as<std::string>();

      if(value.empty()) {
        return lavi::lang::api::to_object(interpreter, false);
      }

      for(char c : value) {
        if(!predicate((unsigned char)c)) {
          return lavi::lang::api::to_object(interpreter, false);
        }
      }

      return lavi::lang::api::to_object(interpreter, true);
    });
  };

  /// @brief Check if the string has only letters.
  /// @return True if it is not empty and all bytes are letters, false otherwise.
  add_character_class_predicate("alpha?", std::isalpha);
  /// @brief Check if the string has only decimal digits.
  /// @return True if it is not empty and all bytes are digits, false otherwise.
  add_character_class_predicate("digit?", std::isdigit);
  /// @brief Check if the string has only hexadecimal digits.
  /// @return True if it is not empty and all bytes are hexadecimal digits, false
  /// otherwise.
  add_character_class_predicate("xdigit?", std::isxdigit);
  /// @brief Check if the string has only letters and decimal digits.
  /// @return True if it is not empty and all bytes are letters or digits, false
  /// otherwise.
  add_character_class_predicate("alnum?", std::isalnum);
  /// @brief Check if the string has only whitespace.
  /// @return True if it is not empty and all bytes are whitespace, false otherwise.
  add_character_class_predicate("space?", std::isspace);
}