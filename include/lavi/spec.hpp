#pragma once

#include <functional>
#include <sstream>
#include <string>
#include <type_traits>
#include <typeinfo>

#include <lavi/lang/api.hpp>

// Specs written in C++.
//
// describe, context and it call the functions of lvspec, which are written in
// Lavi. The values and the matchers stay in C++, so they work with any type.
//
//   LAVI_SPEC {
//     describe("lexer", [] {
//       it("reads a token", [] {
//         expect(1 + 1).to(eq(2));
//       });
//     });
//   }
namespace lavi
{
  namespace spec
  {
    /// @brief The interpreter which is running the specs.
    lavi::lang::interpreter* interpreter();

    void describe(std::string what, std::function<void()> block);
    void context(std::string what, std::function<void()> block);
    void it(std::string what, std::function<void()> block);

    /// @brief Throws the ExpectationNotMetError of lvspec.
    [[noreturn]] void fail(const std::string& message);

    /// @brief Adds a block to be run by the executable. Used by LAVI_SPEC.
    struct registration
    {
      registration(void (*block)());
    };

    /// @brief Converts a value to be shown in a failure message.
    template<typename T>
    std::string inspect(const T& value)
    {
      if constexpr(std::is_same_v<T, bool>) {
        return value ? "true" : "false";
      } else if constexpr(std::is_convertible_v<T, std::string_view>) {
        return "'" + std::string(std::string_view(value)) + "'";
      } else if constexpr(std::is_enum_v<T>) {
        return std::string(typeid(T).name()) + "(" +
          std::to_string(static_cast<long long>(value)) + ")";
      } else if constexpr(requires(std::ostream& out) { out << value; }) {
        std::ostringstream out;
        out << value;
        return out.str();
      } else {
        return std::string("<") + typeid(T).name() + ">";
      }
    }

    template<typename T>
    class eq
    {
    public:
      eq(T value) : expected(std::move(value)) { }

      template<typename Actual>
      bool matches(const Actual& actual) const
      {
        return actual == expected;
      }

      template<typename Actual>
      std::string failure_message(const Actual& actual) const
      {
        return "Expected " + inspect(expected) + ", but got " +
          inspect(actual);
      }

      template<typename Actual>
      std::string negated_failure_message(const Actual&) const
      {
        return "Expected a value different from " + inspect(expected);
      }
    private:
      T expected;
    };

    template<typename T>
    class expectation
    {
    public:
      expectation(const T& value) : actual(value) { }

      template<typename Matcher>
      void to(const Matcher& matcher) const
      {
        if(!matcher.matches(actual)) {
          fail(matcher.failure_message(actual));
        }
      }

      template<typename Matcher>
      void to_not(const Matcher& matcher) const
      {
        if(matcher.matches(actual)) {
          fail(matcher.negated_failure_message(actual));
        }
      }
    private:
      const T& actual;
    };

    template<typename T>
    expectation<T> expect(const T& value)
    {
      return expectation<T>(value);
    }
  };
};

/// @brief Starts a spec file. Use it once per file.
#define LAVI_SPEC \
  static void lavi_spec_block(); \
  static lavi::spec::registration lavi_spec_registration(&lavi_spec_block); \
  static void lavi_spec_block()
