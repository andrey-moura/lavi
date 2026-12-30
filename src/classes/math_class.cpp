#include <cmath>
#include <numbers>

#include "lavi/lang/api.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/exception.hpp"

// Integer, Float and Double as double.
static double number_param(lavi::lang::interpreter* interpreter, size_t index)
{
  const auto& object = interpreter->current_context->positional_params[index];

  if(object->klass == lavi::lang::integer_class) {
    return static_cast<double>(object->as<lavi::lang::int_t>());
  }

  if(object->klass == lavi::lang::double_class) {
    return object->as<double>();
  }

  if(object->klass == lavi::lang::float_class) {
    return object->as<float>();
  }

  throw lavi::lang::exception(interpreter, "Expected a number, got an object of class '" + std::string(object->klass->name) + "'", lavi::lang::type_error_class);
}

void create_math_class()
{
  /// @brief Mathematical functions. The results are Double and the angles are in radians.
  auto math_class = lavi::lang::klass::create_builtin("Math");

  /// @brief Get the value of pi.
  /// @return A Double.
  math_class->define_function("pi", [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::numbers::pi);
  });

  /// @brief Calculate the sine of an angle.
  /// @param x The angle in radians: an Integer, a Float or a Double.
  /// @return A Double.
  /// @throws lavi::lang::exception A TypeError when x is not a number.
  math_class->define_function("sin", { "x" }, [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::sin(number_param(interpreter, 0)));
  });

  /// @brief Calculate the cosine of an angle.
  /// @param x The angle in radians: an Integer, a Float or a Double.
  /// @return A Double.
  /// @throws lavi::lang::exception A TypeError when x is not a number.
  math_class->define_function("cos", { "x" }, [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::cos(number_param(interpreter, 0)));
  });

  /// @brief Calculate the square root of a number.
  /// @param x The number: an Integer, a Float or a Double.
  /// @return A Double. It is NaN when x is negative.
  /// @throws lavi::lang::exception A TypeError when x is not a number.
  math_class->define_function("sqrt", { "x" }, [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::sqrt(number_param(interpreter, 0)));
  });

  /// @brief Round a number down.
  /// @param x The number: an Integer, a Float or a Double.
  /// @return A Double with the largest whole number which is not greater than x.
  /// @throws lavi::lang::exception A TypeError when x is not a number.
  math_class->define_function("floor", { "x" }, [](lavi::lang::interpreter* interpreter) {
    return lavi::lang::api::to_object(interpreter, std::floor(number_param(interpreter, 0)));
  });
}
