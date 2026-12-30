#pragma once

#include <map>
#include <vector>
#include <string_view>
#include <memory>
#include <deque>

#include "lavi/lang/export.hpp"
#include "lavi/lang/function.hpp"

namespace lavi
{
  namespace lang
  {
    class object;
    class function;
    using inline_function = std::shared_ptr<lavi::lang::object>(*)(lavi::lang::interpreter*, std::shared_ptr<lavi::lang::object>&, const lavi::lang::parser::ast_node&);
    class klass;
    struct scope
    {
      public:
        std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> variables;
        std::map<std::string, std::shared_ptr<lavi::lang::function>, std::less<>> functions;
        std::map<std::string, std::shared_ptr<lavi::lang::inline_function>, std::less<>> inline_functions;
      public:
        /// @brief Define a function written in C++, of a class or of the global context. Its position is the line of the call.
        /// @param name The name used to call the function in Lavi.
        /// @param params The parameters. Each one can be "name", "name = value" or "name: value".
        /// @param block The code of the function.
        LAVI_EXPORT_SYMBOL void define_function(
          std::string_view name,
          std::vector<std::string> params,
          lavi::lang::native_block block,
          std::source_location location = std::source_location::current()
        );
        /// @brief Define a function without parameters.
        LAVI_EXPORT_SYMBOL void define_function(
          std::string_view name,
          lavi::lang::native_block block,
          std::source_location location = std::source_location::current()
        );
    };
  }
};