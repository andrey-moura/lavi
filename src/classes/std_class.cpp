#ifdef _WIN32
#   include <Windows.h>
#   include <io.h>
#   include <cstdio>
#else
#   include <unistd.h>
#endif

#include <iostream>
#include <filesystem>
#include <fstream>

#include "lavi/lang/lang.hpp"
#include "lavi/lang/error.hpp"
#include "lavi/lang/api.hpp"
#include "lavi/lang/preprocessor.hpp"
#include "lavi/lang/interpreter.hpp"
#include "lavi/lang/extension.hpp"
#include "lavi/lang/classes.hpp"

static bool is_stdout_terminal()
{
#ifdef _WIN32
    static const bool is_terminal = _isatty(_fileno(stdout));
#else
    static const bool is_terminal = isatty(STDOUT_FILENO);
#endif
    return is_terminal;
}

void create_std_class()
{
    // This is not on builtin list!!
    lavi::lang::std_class = std::make_shared<lavi::lang::klass>("std");

    lavi::lang::std_class->functions["print"] = std::make_shared<lavi::lang::function>("print",std::initializer_list<std::string>{"message"}, [](lavi::lang::interpreter* interpreter) {
        std::shared_ptr<lavi::lang::object> obj = interpreter->current_context->positional_params[0];
        if(obj->klass == lavi::lang::string_class) {
            std::cout << obj->as<std::string>();

            // The text appears immediately in a terminal, but a file or a pipe stays fast
            if(is_stdout_terminal()) {
                std::cout.flush();
            }
        } else {
            //std::string s = obj->klass->instance_functions["to_string"]->call(obj)->as<std::string>();
            //std::cout << s;
            lavi::lang::error::internal("Disabled code reached");
        }

        return nullptr;
    });

    lavi::lang::std_class->functions["out"] = std::make_shared<lavi::lang::function>("out",std::initializer_list<std::string>{"message"}, [](lavi::lang::interpreter* interpreter) {
        std::shared_ptr<lavi::lang::object> obj = interpreter->current_context->positional_params[0];
#ifdef _WIN32
        static bool have_console_have_been_set = false;
        if (!have_console_have_been_set) {
            SetConsoleOutputCP(CP_UTF8);
            have_console_have_been_set = true;
        }
#endif
        if(obj->klass == lavi::lang::string_class) {
            std::cout << obj->as<std::string>() << std::endl;
        } else {
            auto string_object = lavi::lang::api::call(interpreter, "to_string", obj);
            std::cout << string_object->as<std::string>() << std::endl;
        }

        return nullptr;
    });

    lavi::lang::std_class->functions["gets"] = std::make_shared<lavi::lang::function>("gets", [](lavi::lang::interpreter* interpreter) {
        std::string line;
        std::getline(std::cin, line);

        return lavi::lang::api::to_object(interpreter, std::move(line));
    });

    lavi::lang::std_class->functions["system"] = std::make_shared<lavi::lang::function>("system",std::initializer_list<std::string>{"command"}, [](lavi::lang::interpreter* interpreter) {
        auto argument = interpreter->current_context->positional_params[0];
        int code = std::system(argument->as<std::string>().c_str());
#ifdef __linux__
        code = WEXITSTATUS(code);
#endif
        return lavi::lang::api::to_object(interpreter, code);
    });

    lavi::lang::std_class->functions["import"] = std::make_shared<lavi::lang::function>("import",std::initializer_list<std::string>{"module"}, [](lavi::lang::interpreter* interpreter) {
        std::string module = interpreter->current_context->positional_params[0]->as<std::string>();

        // The file which called import
        std::filesystem::path importer;

        if(const auto* caller_node = interpreter->current_context->caller_node) {
            const auto* name_node = caller_node->child_from_type(lavi::lang::parser::ast_node_type::ast_node_declname);

            if(name_node && name_node->token().file_name) {
                importer = *name_node->token().file_name;
            }
        }

        interpreter->stack.push_back(interpreter->global_context);
        interpreter->update_current_context();

        lavi::lang::extension::import(interpreter, module, importer);
        interpreter->stack.pop_back();

        return nullptr;
    });

    lavi::lang::std_class->functions["require"] = std::make_shared<lavi::lang::function>("require",std::initializer_list<std::string>{"module"}, [](lavi::lang::interpreter* interpreter) {
        // yep, the code is kept in memory until the program ends

        std::filesystem::path file_path;
        std::shared_ptr<lavi::lang::object> path_object = interpreter->current_context->positional_params[0];
        if(path_object->klass == lavi::lang::string_class) {
            file_path = path_object->as<std::string>();
        } else if(path_object->klass == lavi::lang::path_class) {
            file_path = path_object->as<std::filesystem::path>();
        } else {
            throw std::runtime_error("invalid path");
        }

        std::string file_path_str = file_path.string();

        std::ifstream f(file_path, std::ios::binary);
        if(!f.is_open()) {
            throw std::runtime_error("Cannot open file: " + file_path_str);
        }

        size_t size = 0;
        f.seekg(0, std::ios::end);
        size = f.tellg();
        f.seekg(0);

        std::string code;
        code.resize(size);
        f.read(code.data(), size);
        code.resize(f.gcount());

        auto global_context = interpreter->global_context;
        
        interpreter->stack.push_back(global_context);
        interpreter->update_current_context();

        const auto& ast = lavi::lang::api::load(interpreter, file_path_str, code);

        auto ret = interpreter->execute(ast);

        interpreter->pop_context();

        return ret;
    });

    // Executes the code in the global context and returns the value of its last expression, such as the class for
    // eval('Engine::Transform').
    lavi::lang::std_class->functions["eval"] = std::make_shared<lavi::lang::function>("eval",std::initializer_list<std::string>{"code"}, [](lavi::lang::interpreter* interpreter) {
        std::string code = interpreter->current_context->positional_params[0]->as<std::string>();

        auto global_context = interpreter->global_context;

        interpreter->stack.push_back(global_context);
        interpreter->update_current_context();

        // The code is the key of the cache, so the same code is parsed once
        const auto& ast = lavi::lang::api::load(interpreter, "eval: " + code, code);

        auto ret = interpreter->execute(ast);

        interpreter->pop_context();

        return ret;
    });

    lavi::lang::std_class->functions["__file__"] = std::make_shared<lavi::lang::function>("__file__", [](lavi::lang::interpreter* interpreter) {
        auto current_context = interpreter->current_context;
        auto caller_node = current_context->caller_node;
        if(caller_node == nullptr) {
            return lavi::lang::api::to_object(interpreter, "<interactive>");
        }
        const lavi::lang::parser::ast_node* ast_node_declname = nullptr;
        if(caller_node->type() == lavi::lang::parser::ast_node_type::ast_node_fn_call) {
            ast_node_declname = caller_node->child_from_type(lavi::lang::parser::ast_node_type::ast_node_declname);
        } else if (caller_node->type() == lavi::lang::parser::ast_node_type::ast_node_declname) {
            ast_node_declname = caller_node;
        }
        if(ast_node_declname == nullptr) {
            return lavi::lang::api::to_object(interpreter, "<unamed>");
        }
        auto file_name = ast_node_declname->token().file_name;
        if(file_name == nullptr) {
            return lavi::lang::api::to_object(interpreter, "<unknown>");
        }
        return lavi::lang::api::to_object(interpreter, *file_name);
    });

    lavi::lang::std_class->functions["__dir__"] = std::make_shared<lavi::lang::function>("__dir__", [](lavi::lang::interpreter* interpreter) {
        auto current_context = interpreter->current_context;
        auto caller_node = current_context->caller_node;
        if(caller_node == nullptr) {
            return lavi::lang::api::to_object(interpreter, "<interactive>");
        }
        const lavi::lang::parser::ast_node* ast_node_declname = nullptr;
        if(caller_node->type() == lavi::lang::parser::ast_node_type::ast_node_fn_call) {
            ast_node_declname = caller_node->child_from_type(lavi::lang::parser::ast_node_type::ast_node_declname);
        } else if (caller_node->type() == lavi::lang::parser::ast_node_type::ast_node_declname) {
            ast_node_declname = caller_node;
        }
        if(ast_node_declname == nullptr) {
            return lavi::lang::api::to_object(interpreter, "<unamed>");
        }
        auto file_name = ast_node_declname->token().file_name;
        if(file_name == nullptr) {
            return lavi::lang::api::to_object(interpreter, "<unknown>");
        }
        std::filesystem::path path(*file_name);
        if(path.has_parent_path()) {
            return lavi::lang::api::to_object(interpreter, path.parent_path().string());
        }
        return lavi::lang::api::to_object(interpreter, ".");
    });

    // Tells if yield has a block to run in the function which calls it.
    lavi::lang::std_class->functions["block_given?"] = std::make_shared<lavi::lang::function>("block_given?", [](lavi::lang::interpreter* interpreter) {
        auto& caller = interpreter->current_context->given_block_lexical_context;

        return lavi::lang::api::to_object(interpreter, caller && (caller->given_block || caller->given_native_block));
    });

    lavi::lang::std_class->functions["__args__"] = std::make_shared<lavi::lang::function>("__args__", [](lavi::lang::interpreter* interpreter) {
        return lavi::lang::api::to_object(interpreter, interpreter->args);
    });
}