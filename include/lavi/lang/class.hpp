#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>

#include "lavi/lang/export.hpp"
#include "lavi/lang/function.hpp"
#include "lavi/lang/interpreter_context.hpp"

namespace lavi {
  namespace lang {
    class object;
    class interpreter;
    class klass : public std::enable_shared_from_this<klass>, public scope
    {
    public:
      //for user code, use create
      klass(std::string_view __name, std::vector<lavi::lang::function> __methods = {});
      ~klass();
    public:
      std::string name;
      std::shared_ptr<lavi::lang::klass> base;
      std::vector<std::shared_ptr<lavi::lang::klass>> deriveds;
      bool is_defined = false;
      // Where the class is defined. It is empty when it is not known.
      source_position position;

      std::map<std::string, lavi::lang::parser::ast_node, std::less<>> instance_variables;
      std::map<std::string, std::shared_ptr<lavi::lang::function>, std::less<>> instance_functions;
      std::map<std::string, std::shared_ptr<lavi::lang::inline_function>, std::less<>> instance_inline_functions;
    public:
      static std::shared_ptr<lavi::lang::klass> create(std::string_view name, source_position position = {});
      static LAVI_EXPORT_SYMBOL std::shared_ptr<lavi::lang::klass> create_builtin(
        std::string_view name,
        std::source_location location = std::source_location::current()
      );
      static void create_builtin_classes();
    public:
      /// @brief Define a function of the class, written in C++. Its position is the line of the call.
      /// @param name The name used to call the function in Lavi.
      /// @param params The parameters. Each one can be "name", "name = value" or "name: value".
      /// @param block The code of the function.
      LAVI_EXPORT_SYMBOL void define_function(
        std::string_view name,
        std::vector<std::string> params,
        lavi::lang::native_block block,
        std::source_location location = std::source_location::current()
      );
      /// @brief Define a function of the class without parameters.
      LAVI_EXPORT_SYMBOL void define_function(
        std::string_view name,
        lavi::lang::native_block block,
        std::source_location location = std::source_location::current()
      );
      /// @brief The same as define_function, for a function of the objects of the class.
      LAVI_EXPORT_SYMBOL void define_instance_function(
        std::string_view name,
        std::vector<std::string> params,
        lavi::lang::native_block block,
        std::source_location location = std::source_location::current()
      );
      /// @brief Define a function of the objects of the class without parameters.
      LAVI_EXPORT_SYMBOL void define_instance_function(
        std::string_view name,
        lavi::lang::native_block block,
        std::source_location location = std::source_location::current()
      );
    };
  };
};