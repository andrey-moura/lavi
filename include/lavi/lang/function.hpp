#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>

#include "lavi/lang/export.hpp"
#include "lavi/lang/parser.hpp"
#include "lavi/lang/source_position.hpp"

namespace lavi {
  namespace lang {
    class object;
    class klass;
    class function;
    class interpreter;
    struct interpreter_context;
    using inline_function = std::shared_ptr<lavi::lang::object>(*)(lavi::lang::interpreter*, std::shared_ptr<lavi::lang::object>&, const lavi::lang::parser::ast_node&);
    // A block written in C++. Its parameters are the positional_params of the current context.
    using native_block = std::function<std::shared_ptr<lavi::lang::object>(lavi::lang::interpreter*)>;
    enum class function_storage_type {
      instance_function,
      class_function,
    };
    struct fn_parameter
    {
      fn_parameter() = default;
      fn_parameter(std::string_view __name);
      fn_parameter(std::string __name, bool __named, lavi::lang::parser::ast_node __default_value_node = lavi::lang::parser::ast_node())
        : name(std::move(__name)), named(__named), default_value_node(std::move(__default_value_node)) {
      }
      std::string name;
      lavi::lang::parser::ast_node default_value_node;
      bool named = false;
    };
    class function
    {
    public:
      std::string name;
      lavi::lang::parser::ast_node block_ast;
      function_storage_type storage_type;
      std::vector<fn_parameter> positional_params;
      std::vector<fn_parameter> named_params;
      std::function<std::shared_ptr<lavi::lang::object>(lavi::lang::interpreter*)> native_function;

      // Only for functions created from a block: the context where the block was written, and the block which
      // was given to that context, used by yield. The block is a copy, because the function can live longer.
      std::shared_ptr<lavi::lang::interpreter_context> lexical_context;
      lavi::lang::parser::ast_node lexical_given_block;

      // Where the function is defined. It is empty when it is not known.
      source_position position;

      function() = default;

      function(std::string_view __name, std::vector<std::string> __params, lavi::lang::parser::ast_node __block)
        : name(__name), block_ast(std::move(__block)) {
        init_params(__params);
      };

      function(std::string_view __name, std::vector<fn_parameter> __params, lavi::lang::parser::ast_node __block)
        : name(__name), block_ast(std::move(__block)) {
        for(auto& param : __params) {
          if(param.named) {
            named_params.push_back(std::move(param));
          } else {
            positional_params.push_back(std::move(param));
          }
        }
      };

      function(std::string_view name, std::vector<std::string> __params, native_block fn, source_position position = {})
        : name(name), native_function(std::move(fn)), position(std::move(position)) {
        init_params(__params);
      }

      function(std::string_view name, native_block fn, source_position position = {})
        : name(name), native_function(std::move(fn)), position(std::move(position)) {
      }

      /// @brief Create a function written in C++. Its position is the line which calls create.
      ///
      /// std::make_shared does not keep the position, because it calls the constructor from the standard library.
      static std::shared_ptr<function> create(
        std::string_view name,
        std::vector<std::string> params,
        native_block fn,
        std::source_location location = std::source_location::current()
      ) {
        return std::make_shared<function>(name, std::move(params), std::move(fn), location);
      }

      static std::shared_ptr<function> create(
        std::string_view name,
        native_block fn,
        std::source_location location = std::source_location::current()
      ) {
        return std::make_shared<function>(name, std::move(fn), location);
      }

      protected:
        LAVI_EXPORT_SYMBOL void init_params(std::vector<std::string> __params);
    };
  }
}