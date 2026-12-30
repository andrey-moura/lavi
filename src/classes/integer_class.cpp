#include <algorithm>
#include <cstdint>
#include <limits>

#include "lavi/lang/lang.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/api.hpp"

#include "add_operators.hpp"

// The parameter of a bitwise operator, which only accepts Integer.
static lavi::lang::int_t integer_param(lavi::lang::interpreter* interpreter, const std::string& op)
{
  const auto& other = interpreter->current_context->positional_params[0];

  if(other->klass != lavi::lang::integer_class) {
    throw std::runtime_error("undefined operator " + op + " (Integer, " + std::string(other->klass->name) + ")");
  }

  return other->as<lavi::lang::int_t>();
}

[[noreturn]] static void throw_negative_shift(lavi::lang::interpreter* interpreter)
{
  throw lavi::lang::exception(interpreter, "Negative shift count", lavi::lang::runtime_error_class);
}

void create_integer_class()
{
  /// @brief A whole number with sign, of 64 bits.
  lavi::lang::integer_class = lavi::lang::klass::create_builtin("Integer");

  /// @brief Calculate the hash of the number, used to find it as a key of a Hash.
  /// @return An Integer. Equal numbers of this class have the same hash.
  lavi::lang::integer_class->define_instance_function("hash", [](lavi::lang::interpreter* interpreter) {
    auto value = interpreter->current_context->self->as<lavi::lang::int_t>();

    return lavi::lang::object::instantiate(interpreter, lavi::lang::integer_class, (lavi::lang::int_t)std::hash<lavi::lang::int_t>{}(value));
  });

  /// @brief Check if the number is different from zero.
  /// @return False if the number is zero, true otherwise.
  lavi::lang::integer_class->define_instance_function("present?", [](lavi::lang::interpreter* interpreter) {
    lavi::lang::int_t i = interpreter->current_context->self->as<lavi::lang::int_t>();
    
    if(i == 0) {
      return lavi::lang::api::to_object(interpreter, false);
    }

    return lavi::lang::api::to_object(interpreter, true);
  });

  /// @brief Convert the number to a string, in base 10.
  /// @return A String.
  lavi::lang::integer_class->define_instance_function("to_string", [](lavi::lang::interpreter* interpreter) {
    lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

    return lavi::lang::api::to_object(interpreter, std::to_string(value));
  });

  /// @brief Get the number as it is written in the code. Same as to_string.
  /// @return A String.
  lavi::lang::integer_class->define_instance_function("inspect", [](lavi::lang::interpreter* interpreter) {
    lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

    return lavi::lang::api::to_object(interpreter, std::to_string(value));
  });

  /// @brief Check if the number is different from zero.
  /// @note It also returns true for negative numbers.
  /// @return False if the number is zero, true otherwise.
  lavi::lang::integer_class->define_instance_function("positive?", [](lavi::lang::interpreter* interpreter) {
    lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

    if(value == 0) {
      return lavi::lang::api::to_object(interpreter, false);
    }

    return lavi::lang::api::to_object(interpreter, true);
  });

  /// @brief Call the given block once for each number from 0 to the value minus 1.
  /// @note All the calls receive the same object, which changes after each one.
  /// @return null. The block is not called when the number is zero or negative.
  /// @throws std::runtime_error When the number is positive and no block is given.
  lavi::lang::integer_class->define_instance_function("times", [](lavi::lang::interpreter* interpreter) {
    lavi::lang::int_t value = interpreter->current_context->self->as<lavi::lang::int_t>();

    if(value <= 0) {
      return nullptr;
    }

    auto iterator_object = lavi::lang::api::to_object(interpreter, 0);

    for(lavi::lang::int_t i = 0; i < value; i++) {

      lavi::lang::api::yield(interpreter, { iterator_object });

      iterator_object->set_native(i + 1);
    }

    return nullptr;
  });

  /// @brief Calculate the bitwise AND of two numbers.
  /// @param other An Integer.
  /// @return A new Integer, with the bits which are 1 in both numbers.
  /// @throws std::runtime_error When other is not an Integer.
  lavi::lang::integer_class->define_instance_function("&", { "other" }, [](lavi::lang::interpreter* interpreter) {
    auto value = interpreter->current_context->self->as<lavi::lang::int_t>();
    auto other = integer_param(interpreter, "&");

    return lavi::lang::api::to_object(interpreter, value & other);
  });

  /// @brief Calculate the bitwise OR of two numbers.
  /// @param other An Integer.
  /// @return A new Integer, with the bits which are 1 in at least one of the numbers.
  /// @throws std::runtime_error When other is not an Integer.
  lavi::lang::integer_class->define_instance_function("|", { "other" }, [](lavi::lang::interpreter* interpreter) {
    auto value = interpreter->current_context->self->as<lavi::lang::int_t>();
    auto other = integer_param(interpreter, "|");

    return lavi::lang::api::to_object(interpreter, value | other);
  });

  /// @brief Calculate the bitwise XOR of two numbers.
  /// @param other An Integer.
  /// @return A new Integer, with the bits which are 1 in only one of the numbers.
  /// @throws std::runtime_error When other is not an Integer.
  lavi::lang::integer_class->define_instance_function("^", { "other" }, [](lavi::lang::interpreter* interpreter) {
    auto value = interpreter->current_context->self->as<lavi::lang::int_t>();
    auto other = integer_param(interpreter, "^");

    return lavi::lang::api::to_object(interpreter, value ^ other);
  });

  /// @brief Invert all the bits of the number.
  /// @return A new Integer, which is the same as -x - 1.
  lavi::lang::integer_class->define_instance_function("~", [](lavi::lang::interpreter* interpreter) {
    auto value = interpreter->current_context->self->as<lavi::lang::int_t>();

    return lavi::lang::api::to_object(interpreter, ~value);
  });

  /// @brief Move the bits to the left, which multiplies the number by 2 for each position.
  /// @param other The number of positions: an Integer which is not negative.
  /// @return A new Integer.
  /// @throws lavi::lang::exception A RuntimeError when the result overflows or other is negative.
  /// @throws std::runtime_error When other is not an Integer.
  lavi::lang::integer_class->define_instance_function("<<", { "other" }, [](lavi::lang::interpreter* interpreter) {
    auto value = interpreter->current_context->self->as<lavi::lang::int_t>();
    auto other = integer_param(interpreter, "<<");

    if(other < 0) {
      throw_negative_shift(interpreter);
    }

    constexpr lavi::lang::int_t bits = std::numeric_limits<lavi::lang::int_t>::digits;

    // Zero never overflows
    if(value == 0) {
      return lavi::lang::api::to_object(interpreter, value);
    }

    if(other > bits) {
      lavi::lang::throw_integer_overflow(interpreter);
    }

    // The bits are moved as unsigned, and moving them back shows if any was lost
    auto result = static_cast<lavi::lang::int_t>(static_cast<uint64_t>(value) << other);

    if(result >> other != value) {
      lavi::lang::throw_integer_overflow(interpreter);
    }

    return lavi::lang::api::to_object(interpreter, result);
  });

  /// @brief Move the bits to the right, which divides the number by 2 for each position.
  /// @param other The number of positions: an Integer which is not negative.
  /// @return A new Integer, rounded down. The sign is kept.
  /// @throws lavi::lang::exception A RuntimeError when other is negative.
  /// @throws std::runtime_error When other is not an Integer.
  lavi::lang::integer_class->define_instance_function(">>", { "other" }, [](lavi::lang::interpreter* interpreter) {
    auto value = interpreter->current_context->self->as<lavi::lang::int_t>();
    auto other = integer_param(interpreter, ">>");

    if(other < 0) {
      throw_negative_shift(interpreter);
    }

    constexpr lavi::lang::int_t bits = std::numeric_limits<lavi::lang::int_t>::digits;

    return lavi::lang::api::to_object(interpreter, value >> std::min(other, bits));
  });

  lavi::lang::add_operators<lavi::lang::int_t>(lavi::lang::integer_class);
}