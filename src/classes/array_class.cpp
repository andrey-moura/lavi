#include <algorithm>

#include "lavi/lang/lang.hpp"
#include "lavi/lang/api.hpp"
#include "lavi/lang/interpreter.hpp"
#include "lavi/lang/error.hpp"

void create_array_class()
{
  lavi::lang::array_class = lavi::lang::klass::create_builtin("Array");

  /// @brief Convert the array to a string, such as [1, "a"].
  /// @return A String with the result of inspect of each item.
  lavi::lang::array_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
    std::string result = "[";

    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

    for(auto& item : items) {
      if(result.size() > 1) {
        result += ", ";
      }

      result += lavi::lang::api::call(interpreter, "inspect", item)->as<std::string>();
    }

    result += "]";

    return lavi::lang::api::to_object(interpreter, std::move(result));
  });

    /// @brief Join the items in one string, using to_string of each item.
    /// @param separator The String to put between the items.
    /// @return A String. It is empty when the array is empty.
    lavi::lang::array_class->instance_functions["join"] = std::make_shared<lavi::lang::function>("join", std::vector<std::string>{"separator"}, [](lavi::lang::interpreter* interpreter) {
      const std::string& separator = interpreter->current_context->positional_params[0]->as<std::string>();
      std::string result;

      std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

      for(auto& item : items) {
        if(result.size()) {
          result += separator;
        }

        result += lavi::lang::api::call(interpreter, "to_string", item)->as<std::string>();
      }

      return lavi::lang::api::to_object(interpreter, std::move(result));
    });

    /// @brief Get the first item, without removing it.
    /// @return The item, or null when the array is empty.
    lavi::lang::array_class->instance_functions["front"] = std::make_shared<lavi::lang::function>("front", [](lavi::lang::interpreter* interpreter) {
      std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

      if(items.empty()) {
        return lavi::lang::api::to_object(interpreter, nullptr);
      }

      return items.front();
    });

    /// @brief Reserve memory for the items. The size of the array does not change.
    /// @param new_capacity An Integer with the number of items to have space for.
    /// @return null.
    lavi::lang::array_class->instance_functions["reserve"] = std::make_shared<lavi::lang::function>("reserve", std::vector<std::string>{"new_capacity"}, [](lavi::lang::interpreter* interpreter) {
      std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();
      size_t new_capacity = interpreter->current_context->positional_params[0]->as<lavi::lang::int_t>();
      items.reserve(new_capacity);
      return nullptr;
    });

    /// @brief Get the number of items.
    /// @return An Integer.
    lavi::lang::array_class->instance_functions["size"] = std::make_shared<lavi::lang::function>("size", [](lavi::lang::interpreter* interpreter) {
      std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

      return lavi::lang::api::to_object(interpreter, items.size());
    });

  /// @brief Add a copy of an item to the end. Changes the array.
  /// @param item The object to copy.
  /// @return null.
  lavi::lang::array_class->instance_functions["push"] = std::make_shared<lavi::lang::function>("push", std::initializer_list<std::string>{"item"}, [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

    items.push_back(interpreter->current_context->positional_params[0]->native_copy());

  return nullptr;
  });

  /// @brief Remove the last item and return it. Changes the array.
  /// @return The removed item, or null when the array is empty.
  lavi::lang::array_class->instance_functions["pop"] = std::make_shared<lavi::lang::function>("pop", [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

    if(items.empty()) {
      return lavi::lang::api::to_object(interpreter, nullptr);
    }

      auto item = items.back();
    items.pop_back();

    return item;
  });

  /// @brief Check if the array has no items.
  /// @return True if the array is empty, false otherwise.
  lavi::lang::array_class->instance_functions["empty?"] = std::make_shared<lavi::lang::function>("empty?", [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

    bool is_empty = items.empty();

    return lavi::lang::api::to_object(interpreter, is_empty);
  });

  /// @brief Check if an item is in the array, using its == function.
  /// @param item The object to look for.
  /// @return True if an equal item is found, false otherwise.
  lavi::lang::array_class->instance_functions["include?"] = std::make_shared<lavi::lang::function>("include?", std::initializer_list<std::string>{"item"}, [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

    auto& item = interpreter->current_context->positional_params[0];

    for(auto& i : items) {
      auto result = lavi::lang::api::call(interpreter, "==", item, { i });
      if(lavi::lang::api::is_truthy(interpreter, result)) {
        return lavi::lang::api::to_object(interpreter, true);
      }
    }

    return lavi::lang::api::to_object(interpreter, false);
  });

  /// @brief Get the item at a position.
  /// @param index An Integer with the position, starting at 0.
  /// @return The item, or null when the position is out of range.
  lavi::lang::array_class->instance_functions["[]"] = std::make_shared<lavi::lang::function>("[]", std::initializer_list<std::string>{"index"}, [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

    auto index = interpreter->current_context->positional_params[0]->as<lavi::lang::int_t>();

    if(index < 0 || index >= static_cast<lavi::lang::int_t>(items.size())) {
      return lavi::lang::api::to_object(interpreter, nullptr);
    }

    return items[index];
  });

  /// @brief Check if the array is equal to another object.
  /// @param other The object to compare. It can be of any class.
  /// @return True if it is an Array of the same size and the items are equal, in the
  /// same order, false otherwise.
  lavi::lang::array_class->instance_functions["=="] = std::make_shared<lavi::lang::function>("==", std::initializer_list<std::string>{"other"}, [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();
    if(interpreter->current_context->positional_params[0]->klass != lavi::lang::array_class) {
      return lavi::lang::api::to_object(interpreter, false);
    }
    auto& other_items = interpreter->current_context->positional_params[0]->as<std::vector<std::shared_ptr<lavi::lang::object>>>();
    if(items.size() != other_items.size()) {
      return lavi::lang::api::to_object(interpreter, false);
    }
    for(size_t i = 0; i < other_items.size(); ++i) {
      auto result = lavi::lang::api::call(interpreter, "==", items[i], { other_items[i] });
      if(result->klass == lavi::lang::false_class) {
        return result;
      }
    }
    return lavi::lang::api::to_object(interpreter, true);
  });

  /// @brief Call the given block with each item.
  /// @return null.
  /// @throws std::runtime_error When there are items and no block is given.
  lavi::lang::array_class->instance_functions["each"] = std::make_shared<lavi::lang::function>("each", [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

    for(auto& item : items) {
      lavi::lang::api::yield(interpreter, { item } );
    }

    return nullptr;
  });

  /// @brief Call the given block with each item and collect the results.
  /// @return A new Array with the results.
  /// @throws std::runtime_error When there are items and no block is given.
  lavi::lang::array_class->instance_functions["map"] = std::make_shared<lavi::lang::function>("map", [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

    std::vector<std::shared_ptr<lavi::lang::object>> new_items;
    new_items.reserve(items.size());

    for(auto& item : items) {
      auto result = lavi::lang::api::yield(interpreter, { item } );

      new_items.push_back(result);
    }

    return lavi::lang::api::to_object(interpreter, std::move(new_items));
  });

  /// @brief Replace each item with the result of the given block. Changes the array.
  /// @return The same array.
  /// @throws std::runtime_error When there are items and no block is given.
  lavi::lang::array_class->instance_functions["map!"] = std::make_shared<lavi::lang::function>("map!", [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();

    for(size_t i = 0; i < items.size(); ++i) {
      auto& item = items[i];

      auto result = lavi::lang::api::yield(interpreter, { item } );

      items[i] = result;
    }

    return interpreter->current_context->self->shared_from_this();
  });

  /// @brief Get the items in ascending order, using their < function.
  /// @return A new Array. The original one does not change.
  lavi::lang::array_class->instance_functions["sort"] = std::make_shared<lavi::lang::function>("sort", [](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();
    std::vector<std::shared_ptr<lavi::lang::object>> sorted_items = items;
    std::sort(sorted_items.begin(), sorted_items.end(),
      [interpreter](const std::shared_ptr<lavi::lang::object> & a, const std::shared_ptr<lavi::lang::object> & b) {
        auto result = lavi::lang::api::call(interpreter, "<", a, { b });
        return lavi::lang::api::is_truthy(interpreter, result);
      });

    return lavi::lang::api::to_object(interpreter, std::move(sorted_items));
  });

  /// @brief Find the first item for which the given block returns a truthy value.
  /// @return The item, or null when it is not found.
  /// @throws std::runtime_error When there are items and no block is given.
  lavi::lang::array_class->instance_functions["find"] = std::make_shared<lavi::lang::function>("find", [](lavi::lang::interpreter* interpreter) -> std::shared_ptr<lavi::lang::object> {
    std::vector<std::shared_ptr<lavi::lang::object>>& items = interpreter->current_context->self->as<std::vector<std::shared_ptr<lavi::lang::object>>>();
    for(auto& item : items) {
      auto result = lavi::lang::api::yield(interpreter, { item } );
      if(lavi::lang::api::is_truthy(interpreter, result)) {
        return item;
      }
    }

    return nullptr;
  });
}