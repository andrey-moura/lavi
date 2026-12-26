#pragma once

#include <vector>
#include <memory>

#include <lavi/lang/export.hpp>
#include <lavi/lang/parser.hpp>
#include <lavi/lang/class.hpp>
#include <lavi/lang/function.hpp>
#include <lavi/lang/object.hpp>
#include <lavi/lang/interpreter_context.hpp>

namespace lavi
{
    namespace lang
    {
        class extension;
        // This class is responsible of storing all resources needed by an andylang program.
        // It will store all classes, objects, methods, variables, call stack, etc.
        class interpreter
        {
        public:
            /// @brief Construct a new interpreter object. When the interpreter object is constructed, it will
            // initialize all resources needed to run the interpreter. If you want to declare the interpreter
            // but not initialize it, you can use a interpreter pointer and initialize it later.
            interpreter();
            ~interpreter() = default;
        public:
            std::filesystem::path input_file_path;
            lavi::lang::lexer* main_lexer = nullptr;
        public:
            /// @brief Load a class into the vm. The class is kept alive by the vm untill it is destroyed.
            /// @param klass The class to be loaded. It is kept alive by the vm untill it is destroyed. It is globally accessible.
            LAVI_EXPORT_SYMBOL void load(std::shared_ptr<lavi::lang::klass> klass);

            /// @brief Exeuctes a syntax tree into the interpreter. Note that if the code has while loops with no exit condition, this method will never return.
            /// @param klass The syntax tree to exeuctes. All its childs (not recursively) will be executed.
            std::shared_ptr<lavi::lang::object> execute(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_inline(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_unit(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_context(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_classdecl(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_classdecl_base(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_fn_decl(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_alias(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_fn_return(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_fn_call(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_fn_params(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_fn_object(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_valuedecl(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_pair(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_interpolated_string(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_arraydecl(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_hashdecl(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_vardecl(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_decltype(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_declname(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_declstatic(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_conditional(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_while(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_loop_control(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_else(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_condition(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_yield(const lavi::lang::parser::ast_node& source_code);
            // Runs a C++ block in a new context.
            std::shared_ptr<lavi::lang::object> execute_native_block(
                lavi::lang::native_block block,
                std::vector<std::shared_ptr<lavi::lang::object>> positional_params = {},
                std::shared_ptr<lavi::lang::object> self = nullptr
            );
            std::shared_ptr<lavi::lang::object> execute_try(const lavi::lang::parser::ast_node& source_code);
            std::shared_ptr<lavi::lang::object> execute_throw(const lavi::lang::parser::ast_node& source_code);

            LAVI_EXPORT_SYMBOL std::shared_ptr<lavi::lang::klass> find_class(const std::string_view& name);
            /// @brief Add the declarations of a class body (functions, variables, enums and classes) to the class.
            /// @param klass The class.
            /// @param body The context node with the declarations.
            /// @param is_namespace True to make all the functions static.
            void define_class_body(const std::shared_ptr<lavi::lang::klass>& klass, const lavi::lang::parser::ast_node& body, bool is_namespace = false);

            void load_extension(lavi::lang::extension* extension);

            std::shared_ptr<lavi::lang::interpreter_context> current_context = nullptr;
            std::shared_ptr<lavi::lang::interpreter_context> previous_context = nullptr;
            std::shared_ptr<lavi::lang::interpreter_context> global_context = nullptr;

            /// @brief The call stack.
            std::vector<std::shared_ptr<interpreter_context>> stack;
            std::vector<std::string_view> args;
        protected:
            std::vector<lavi::lang::extension*> extensions;

            bool is_global_context() const
            {
                return stack.size() == 1;
            }
            public:

            void update_current_context();
            void push_context();
            void push_block_context();
            void push_context(std::shared_ptr<lavi::lang::object> object);
            void pop_context();
            /// @brief Pops a block context, propagating its control flow (break, next and return) to the parent context.
            void pop_block_context();
            /// @brief Handles the control flow after an iteration of a loop body.
            /// @return Whether the loop must stop.
            bool finish_loop_iteration();
            void set_current_context_object(std::shared_ptr<lavi::lang::object> object);
            void push_context_with_object(std::shared_ptr<lavi::lang::object> object);
        protected:
            /// @brief Initialize the interpreter. This method will create the global classes and objects. It also load extensions.
            void init();
        public:
            // At the end, so it does not move the other members, which are used by the extensions already built
            /// @brief The contexts used by the functions created from blocks. They can be out of the stack.
            std::vector<std::weak_ptr<interpreter_context>> captured_contexts;
            /// @brief The folder where the project was built. Its extensions are imported first. It can be empty.
            std::filesystem::path build_directory;
            /// @brief Keeps main_lexer alive after the evaluation, because it is used by the code loaded later.
            std::shared_ptr<lavi::lang::lexer> main_lexer_owner;
        };
    }  
}; // namespace lavi