#pragma once
#include "lavi/lang/int.hpp"
#include <limits>
#include <type_traits>

#include "lavi/lang/class.hpp"
#include "lavi/lang/function.hpp"
#include "lavi/lang/object.hpp"
#include "lavi/lang/api.hpp"
#include "lavi/lang/exception.hpp"

namespace lavi
{
  namespace lang
  {
    [[noreturn]] inline void throw_integer_overflow(lavi::lang::interpreter* interpreter)
    {
      throw lavi::lang::exception(interpreter, "Integer overflow", lavi::lang::runtime_error_class);
    }

    /// @brief Calculates 'left op right' as T, the type of the left operand.
    /// @tparam op The operator: '+', '-', '*' or '/'.
    /// @throws lavi::lang::exception A RuntimeError when T is an Integer and the result does not fit in it.
    template<char op, typename T, typename U>
    T calculate(lavi::lang::interpreter* interpreter, T left, U right)
    {
      if constexpr(std::is_integral_v<T> && std::is_integral_v<U>) {
        constexpr T min = std::numeric_limits<T>::min();
        constexpr T max = std::numeric_limits<T>::max();

        // Checked before calculating, because a signed overflow is undefined behavior
        bool overflow = false;

        if constexpr(op == '+') {
          overflow = right > 0 ? left > max - right : left < min - right;
        } else if constexpr(op == '-') {
          overflow = right > 0 ? left < min + right : left > max + right;
        } else if constexpr(op == '*') {
          if(left > 0) {
            overflow = right > 0 ? left > max / right : right < min / left;
          } else if(left < 0) {
            overflow = right > 0 ? left < min / right : right < max / left;
          }
        } else {
          overflow = left == min && right == -1;
        }

        if(overflow) {
          throw_integer_overflow(interpreter);
        }
      }

      auto result = [&]() {
        if constexpr(op == '+') {
          return left + right;
        } else if constexpr(op == '-') {
          return left - right;
        } else if constexpr(op == '*') {
          return left * right;
        } else {
          return left / right;
        }
      }();

      if constexpr(std::is_integral_v<T> && std::is_floating_point_v<U>) {
        // The first value which does not fit. The comparison is also false for NaN.
        constexpr double limit = -static_cast<double>(std::numeric_limits<T>::min());

        if(!(result >= -limit && result < limit)) {
          throw_integer_overflow(interpreter);
        }
      }

      return static_cast<T>(result);
    }
  }
}


#define UNARY_OPERATOR_INLINE(op, T) \
  [](lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object>& object, const lavi::lang::parser::ast_node& source_code) { \
    T& value = object->as<T>(); \
    value = lavi::lang::calculate<#op[0]>(interpreter, value, static_cast<T>(1)); \
    return object; \
  }

#define BINARY_ASSIGNMENT_OPERATOR_INLINE(op, T) \
  [](lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object>& object, const lavi::lang::parser::ast_node& source_code) { \
    const auto* params_node = source_code.child_from_type(lavi::lang::parser::ast_node_type::ast_node_fn_params); \
    if (!params_node || params_node->childrens().size() != 1) { \
      throw std::runtime_error(std::string(object->klass->name) + "::operator " #op " requires exactly one parameter"); \
    } \
    const auto& param = params_node->childrens()[0]; \
    T& value = object->as<T>(); \
    if (param.type() != lavi::lang::parser::ast_node_type::ast_node_valuedecl || param.token().type != lavi::lang::lexer::token_type::token_literal) { \
      throw std::runtime_error(std::string(object->klass->name) + "::operator " #op " requires a numeric literal"); \
    } \
    switch(param.token().kind) { \
    case lavi::lang::lexer::token_kind::token_integer: \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, param.token().integer_literal); \
      break; \
    case lavi::lang::lexer::token_kind::token_float: \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, param.token().float_literal); \
      break; \
    case lavi::lang::lexer::token_kind::token_double: \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, param.token().double_literal); \
      break; \
    default: \
      throw std::runtime_error(std::string(object->klass->name) + "::operator " #op " requires a numeric literal"); \
    } \
    return object; \
  }
#define BINARY_COMPARISON_OPERATOR_INLINE(op, T) \
  [](lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object>& object, const lavi::lang::parser::ast_node& source_code) { \
    const auto* params_node = source_code.child_from_type(lavi::lang::parser::ast_node_type::ast_node_fn_params); \
    if (!params_node || params_node->childrens().size() != 1) { \
      throw std::runtime_error(std::string(object->klass->name) + "::operator " #op " requires exactly one parameter"); \
    } \
    const auto& param = params_node->childrens()[0]; \
    T& value = object->as<T>(); \
    bool comparison_result = false; \
    if (param.type() != lavi::lang::parser::ast_node_type::ast_node_valuedecl || param.token().type != lavi::lang::lexer::token_type::token_literal) { \
      throw std::runtime_error(std::string(object->klass->name) + "::operator " #op " requires a numeric literal"); \
    } \
    switch(param.token().kind) { \
    case lavi::lang::lexer::token_kind::token_integer: \
      comparison_result = value op param.token().integer_literal; \
      break; \
    case lavi::lang::lexer::token_kind::token_float: \
      comparison_result = value op param.token().float_literal; \
      break; \
    case lavi::lang::lexer::token_kind::token_double: \
      comparison_result = value op param.token().double_literal; \
      break; \
    default: \
      throw std::runtime_error(std::string(object->klass->name) + "::operator " #op " requires a numeric literal"); \
    } \
    return lavi::lang::api::to_object(interpreter, comparison_result); \
  }
#define BINARY_ARITHMETIC_OPERATOR_INLINE(op, T) \
  [](lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object>& object, const lavi::lang::parser::ast_node& source_code) { \
    const auto* params_node = source_code.child_from_type(lavi::lang::parser::ast_node_type::ast_node_fn_params); \
    if (!params_node || params_node->childrens().size() != 1) { \
      throw std::runtime_error(std::string(object->klass->name) + "::operator " #op " requires exactly one parameter"); \
    } \
    const auto& param = params_node->childrens()[0]; \
    T value = object->as<T>(); \
    if (param.type() != lavi::lang::parser::ast_node_type::ast_node_valuedecl || param.token().type != lavi::lang::lexer::token_type::token_literal) { \
      throw std::runtime_error(std::string(object->klass->name) + "::operator " #op " requires a numeric literal"); \
    } \
    switch(param.token().kind) { \
    case lavi::lang::lexer::token_kind::token_integer: \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, param.token().integer_literal); \
      break; \
    case lavi::lang::lexer::token_kind::token_float: \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, param.token().float_literal); \
      break; \
    case lavi::lang::lexer::token_kind::token_double: \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, param.token().double_literal); \
      break; \
    default: \
      throw std::runtime_error(std::string(object->klass->name) + "::operator " #op " requires a numeric literal"); \
    } \
    return lavi::lang::object::instantiate(interpreter, object->klass, value); \
  }

#define UNARY_OPERATOR(op, T) \
  lavi::lang::function(#op, [](lavi::lang::interpreter* interpreter) { \
    T& value = interpreter->current_context->self->as<T>(); \
    value = lavi::lang::calculate<#op[0]>(interpreter, value, static_cast<T>(1)); \
    return interpreter->current_context->self->shared_from_this(); \
  }, std::source_location::current())

#define BINARY_ASSIGNMENT_OPERATOR(op, T) \
  lavi::lang::function(#op, { "other" }, [](lavi::lang::interpreter* interpreter) { \
    const auto& params = interpreter->current_context->positional_params; \
    T& value = interpreter->current_context->self->as<T>(); \
    auto& param = params[0]; \
    if (params[0]->klass == lavi::lang::integer_class) { \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, params[0]->as<lavi::lang::int_t>()); \
    } else if (params[0]->klass == lavi::lang::float_class) { \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, params[0]->as<float>()); \
    } else if (params[0]->klass == lavi::lang::double_class) { \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, params[0]->as<double>()); \
    } else { \
      throw std::runtime_error("undefined operator " #op " (" + std::string(interpreter->current_context->self->klass->name) + ", " + std::string(params[0]->klass->name) + ")"); \
    } \
    return interpreter->current_context->self->shared_from_this(); \
  }, std::source_location::current())

#define BINARY_COMPARISON_OPERATOR(op, T) \
  lavi::lang::function(#op, { "other" }, [](lavi::lang::interpreter* interpreter) { \
    const auto& params = interpreter->current_context->positional_params; \
    std::shared_ptr<lavi::lang::object> other = params[0]; \
    T& value = interpreter->current_context->self->as<T>(); \
    bool comparison_result = false; \
    if (params[0]->klass == lavi::lang::integer_class) { \
      comparison_result = value op params[0]->as<lavi::lang::int_t>(); \
    } else if (params[0]->klass == lavi::lang::float_class) { \
      comparison_result = value op params[0]->as<float>(); \
    } else if (params[0]->klass == lavi::lang::double_class) { \
      comparison_result = value op params[0]->as<double>(); \
    } else { \
      throw std::runtime_error("undefined operator " #op " (" + std::string(interpreter->current_context->self->klass->name) + ", " + std::string(params[0]->klass->name) + ")"); \
    } \
    return lavi::lang::api::to_object(interpreter, comparison_result); \
  }, std::source_location::current())

#define BINARY_ARITHMETIC_OPERATOR(op, T) \
  lavi::lang::function(#op, { "other" }, [](lavi::lang::interpreter* interpreter) { \
    auto object = interpreter->current_context->self->shared_from_this(); \
    auto other = interpreter->current_context->positional_params[0]; \
    const auto& params = interpreter->current_context->positional_params; \
    T value = interpreter->current_context->self->as<T>(); \
    if (other->klass == lavi::lang::integer_class) { \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, other->as<lavi::lang::int_t>()); \
    } else if (other->klass == lavi::lang::float_class) { \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, other->as<float>()); \
    } else if (other->klass == lavi::lang::double_class) { \
      value = lavi::lang::calculate<#op[0]>(interpreter, value, other->as<double>()); \
    } else { \
      throw std::runtime_error("undefined operator " #op " (" + std::string(interpreter->current_context->self->klass->name) + ", " + std::string(params[0]->klass->name) + ")"); \
    } \
    return lavi::lang::object::instantiate(interpreter, object->klass, value); \
  }, std::source_location::current())

namespace lavi
{
  namespace lang  
  {
    template<typename T>
    void add_operators(std::shared_ptr<lavi::lang::klass> klass)
    {
      std::map<std::string_view, lavi::lang::inline_function> inline_functions = {
        { "++", UNARY_OPERATOR_INLINE(++, T) },
        { "--", UNARY_OPERATOR_INLINE(--, T) },
        { "+=", BINARY_ASSIGNMENT_OPERATOR_INLINE(+=, T) },
        { "-=", BINARY_ASSIGNMENT_OPERATOR_INLINE(-=, T) },
        { "*=", BINARY_ASSIGNMENT_OPERATOR_INLINE(*=, T) },
        { "/=", BINARY_ASSIGNMENT_OPERATOR_INLINE(/=, T) },
        { "==", BINARY_COMPARISON_OPERATOR_INLINE(==, T) },
        { "!=", BINARY_COMPARISON_OPERATOR_INLINE(!=, T) },
        { "<",  BINARY_COMPARISON_OPERATOR_INLINE(<, T)  },
        { ">",  BINARY_COMPARISON_OPERATOR_INLINE(>, T)  },
        { "<=", BINARY_COMPARISON_OPERATOR_INLINE(<=, T) },
        { ">=", BINARY_COMPARISON_OPERATOR_INLINE(>=, T) },
        { "+",  BINARY_ARITHMETIC_OPERATOR_INLINE(+, T)  },
        { "-",  BINARY_ARITHMETIC_OPERATOR_INLINE(-, T)  },
        { "*",  BINARY_ARITHMETIC_OPERATOR_INLINE(*, T)  },
        { "/",  BINARY_ARITHMETIC_OPERATOR_INLINE(/, T)  }
      };
      std::map<std::string_view, lavi::lang::function> instance_functions = {
        /// @brief Add 1 to the number. Changes the number.
        /// @return The same object.
        /// @throws lavi::lang::exception A RuntimeError when an Integer overflows.
        { "++", UNARY_OPERATOR(++, T) },
        /// @brief Subtract 1 from the number. Changes the number.
        /// @return The same object.
        /// @throws lavi::lang::exception A RuntimeError when an Integer overflows.
        { "--", UNARY_OPERATOR(--, T) },
        /// @brief Add another number to this one. Changes the number.
        /// @param other An Integer, a Float or a Double.
        /// @return The same object. Its class does not change.
        /// @throws lavi::lang::exception A RuntimeError when an Integer overflows.
        /// @throws std::runtime_error When other is not a number.
        { "+=", BINARY_ASSIGNMENT_OPERATOR(+=, T) },
        /// @brief Subtract another number from this one. Changes the number.
        /// @param other An Integer, a Float or a Double.
        /// @return The same object. Its class does not change.
        /// @throws lavi::lang::exception A RuntimeError when an Integer overflows.
        /// @throws std::runtime_error When other is not a number.
        { "-=", BINARY_ASSIGNMENT_OPERATOR(-=, T) },
        /// @brief Multiply this number by another one. Changes the number.
        /// @param other An Integer, a Float or a Double.
        /// @return The same object. Its class does not change.
        /// @throws lavi::lang::exception A RuntimeError when an Integer overflows.
        /// @throws std::runtime_error When other is not a number.
        { "*=", BINARY_ASSIGNMENT_OPERATOR(*=, T) },
        /// @brief Divide this number by another one. Changes the number.
        /// @param other An Integer, a Float or a Double.
        /// @return The same object. Its class does not change.
        /// @throws lavi::lang::exception A RuntimeError when an Integer overflows.
        /// @throws std::runtime_error When other is not a number.
        { "/=", BINARY_ASSIGNMENT_OPERATOR(/=, T) },
        /// @brief Check if this number is equal to another one.
        /// @param other An Integer, a Float or a Double.
        /// @return True if it is, false otherwise.
        /// @throws std::runtime_error When other is not a number.
        { "==", BINARY_COMPARISON_OPERATOR(==, T) },
        /// @brief Check if this number is different from another one.
        /// @param other An Integer, a Float or a Double.
        /// @return True if it is, false otherwise.
        /// @throws std::runtime_error When other is not a number.
        { "!=", BINARY_COMPARISON_OPERATOR(!=, T) },
        /// @brief Check if this number is less than another one.
        /// @param other An Integer, a Float or a Double.
        /// @return True if it is, false otherwise.
        /// @throws std::runtime_error When other is not a number.
        { "<",  BINARY_COMPARISON_OPERATOR(<, T)  },
        /// @brief Check if this number is greater than another one.
        /// @param other An Integer, a Float or a Double.
        /// @return True if it is, false otherwise.
        /// @throws std::runtime_error When other is not a number.
        { ">",  BINARY_COMPARISON_OPERATOR(>, T)  },
        /// @brief Check if this number is less than or equal to another one.
        /// @param other An Integer, a Float or a Double.
        /// @return True if it is, false otherwise.
        /// @throws std::runtime_error When other is not a number.
        { "<=", BINARY_COMPARISON_OPERATOR(<=, T) },
        /// @brief Check if this number is greater than or equal to another one.
        /// @param other An Integer, a Float or a Double.
        /// @return True if it is, false otherwise.
        /// @throws std::runtime_error When other is not a number.
        { ">=", BINARY_COMPARISON_OPERATOR(>=, T) },
        /// @brief Add another number to this one, without changing it.
        /// @param other An Integer, a Float or a Double.
        /// @return A new number of the same class as this one.
        /// @throws lavi::lang::exception A RuntimeError when an Integer overflows.
        /// @throws std::runtime_error When other is not a number.
        { "+",  BINARY_ARITHMETIC_OPERATOR(+, T)  },
        /// @brief Subtract another number from this one, without changing it.
        /// @param other An Integer, a Float or a Double.
        /// @return A new number of the same class as this one.
        /// @throws lavi::lang::exception A RuntimeError when an Integer overflows.
        /// @throws std::runtime_error When other is not a number.
        { "-",  BINARY_ARITHMETIC_OPERATOR(-, T)  },
        /// @brief Multiply this number by another one, without changing it.
        /// @param other An Integer, a Float or a Double.
        /// @return A new number of the same class as this one.
        /// @throws lavi::lang::exception A RuntimeError when an Integer overflows.
        /// @throws std::runtime_error When other is not a number.
        { "*",  BINARY_ARITHMETIC_OPERATOR(*, T)  },
        /// @brief Divide this number by another one, without changing it.
        /// @param other An Integer, a Float or a Double.
        /// @return A new number of the same class as this one.
        /// @throws lavi::lang::exception A RuntimeError when an Integer overflows.
        /// @throws std::runtime_error When other is not a number.
        { "/",  BINARY_ARITHMETIC_OPERATOR(/, T)  },
      };
      if constexpr (std::is_same_v<T, lavi::lang::int_t>) {
        /// @brief Calculate the remainder of the division. Only Integer has it.
        /// @param other An Integer. It must not be zero.
        /// @return A new Integer, with the sign of this number.
        /// @throws std::runtime_error When other is not an Integer.
        klass->define_instance_function("%", { "other" }, [](lavi::lang::interpreter* interpreter) {
          auto object = interpreter->current_context->self->shared_from_this();
          auto other = interpreter->current_context->positional_params[0];
          if(other->klass != lavi::lang::integer_class) {
            throw std::runtime_error("undefined operator % (" + std::string(object->klass->name) + ", " + std::string(other->klass->name) + ")");
          }
          lavi::lang::int_t value = object->as<lavi::lang::int_t>();
          lavi::lang::int_t divisor = other->as<lavi::lang::int_t>();
          // The smallest Integer % -1 crashes the program
          value = divisor == -1 ? 0 : value % divisor;
          return lavi::lang::object::create(interpreter, object->klass, value);
        });
        /// @brief The same as the % function, for when other is an Integer literal.
        /// @param source_code The node of the call, with the literal.
        /// @return A new Integer, with the sign of this number.
        /// @throws std::runtime_error When the parameter is not an Integer literal.
        klass->instance_inline_functions["%"] = std::make_shared<lavi::lang::inline_function>([](lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object>& object, const lavi::lang::parser::ast_node& source_code) {
          const auto* params_node = source_code.child_from_type(lavi::lang::parser::ast_node_type::ast_node_fn_params);
          if (!params_node || params_node->childrens().size() != 1) {
            throw std::runtime_error(std::string(object->klass->name) + "::operator % requires exactly one parameter");
          }
          const auto& other = params_node->childrens()[0];
          if(other.type() != lavi::lang::parser::ast_node_type::ast_node_valuedecl ||
             other.token().type != lavi::lang::lexer::token_type::token_literal ||
             other.token().kind != lavi::lang::lexer::token_kind::token_integer) {
            throw std::runtime_error(std::string(object->klass->name) + "::operator % requires an integer literal");
          }
          lavi::lang::int_t value = object->as<lavi::lang::int_t>();
          lavi::lang::int_t divisor = other.token().integer_literal;
          // The smallest Integer % -1 crashes the program
          value = divisor == -1 ? 0 : value % divisor;
          return lavi::lang::object::create(interpreter, object->klass, value);
        });
      }
      for(auto& [name, func_ptr] : inline_functions) {
        klass->instance_inline_functions[std::string(name)] = std::make_shared<lavi::lang::inline_function>(func_ptr);
      }
      for(auto& [name, func] : instance_functions) {
        klass->instance_functions[std::string(name)] = std::make_shared<lavi::lang::function>(std::move(func));
      }
    }
  };
};