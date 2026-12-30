#pragma once

#include <deque>
#include <set>
#include "lavi/lang/function.hpp"
#include "lavi/lang/scope.hpp"

namespace lavi
{
  namespace lang
  {
    class klass;
    class object;
    class parser;
    // The context of the interpreter execution.
    struct interpreter_context : public lavi::lang::scope
    {
      std::shared_ptr<lavi::lang::object> self;
      std::shared_ptr<lavi::lang::klass> klass;

      std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params;
      std::vector<std::shared_ptr<lavi::lang::object>> positional_params;
      
      const lavi::lang::parser::ast_node* given_block = nullptr;
      // Used instead of given_block when the function is called from C++.
      lavi::lang::native_block given_native_block;

      bool did_break = false;
      bool did_next = false;
      bool did_return = false;

      bool catching_exception = false;
      std::shared_ptr<lavi::lang::object> return_value;
      bool is_block_context = false;
      // A function created from a block uses the variables of this context, even after it is popped.
      bool is_captured = false;
      std::shared_ptr<lavi::lang::interpreter_context> lexical_parent = nullptr;
      std::shared_ptr<lavi::lang::interpreter_context> given_block_lexical_context = nullptr;
      const lavi::lang::parser::ast_node* caller_node = nullptr;

      std::map<std::string, std::shared_ptr<lavi::lang::klass>, std::less<>> forward_declarations;

      std::string fully_qualified_name(std::string_view name) const;

      /// @brief Give access to the context where the block of the function was written, if it was created from one.
      /// @param function The function which will be executed in this context.
      void use_lexical_context_of(const lavi::lang::function& function);

      /// @brief Set the context where the block of this context was written. The block uses its variables, and yields to
      /// the block given to it.
      /// @param parent The context where the block was written. It can be null.
      void set_lexical_parent_of_block(std::shared_ptr<lavi::lang::interpreter_context> parent);

      // At the end, so it does not move the other members, which are used by the extensions already built
      /// @brief The names of the variables which are parameters. Their objects can also be used by the caller.
      std::set<std::string, std::less<>> parameters;

      // The object whose functions can be called in this context. They are searched in its class, and not copied to
      // the functions of the context, because this is done in each function call.
      std::shared_ptr<lavi::lang::object> functions_object;

      // The functions which every context has, such as send. They are searched last, so a class can define its own.
      static std::map<std::string, std::shared_ptr<lavi::lang::function>, std::less<>> default_functions;

      /// @brief Find a function of this context, or of the classes of its object and of the base instances.
      /// @return The function, or null.
      std::shared_ptr<lavi::lang::function> find_function(std::string_view name) const;

      void set_parameter(const std::string& name, std::shared_ptr<lavi::lang::object> value);
    };
  }; // namespace lang
}; // namespace lavi
