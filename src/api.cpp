#include <fstream>
#include <string>

#include "lavi/lang/api.hpp"
#include "lavi/lang/preprocessor.hpp"
#include "lavi/lang/lexer.hpp"
#include "lavi/lang/parser.hpp"
#include "lavi/lang/error.hpp"

extern void create_builtin_libs();

std::map<std::string, lavi::lang::parser::ast_node, std::less<>> node_cache;

namespace lavi
{
    namespace lang
    {
        // Defined in class.cpp
        const std::shared_ptr<lavi::lang::function>& default_init();

        namespace api
        {
            std::shared_ptr<lavi::lang::object> evaluate(lavi::lang::interpreter* interpreter, std::filesystem::path path, int argc, char** argv)
            {
                lavi::lang::parser::ast_node root_node;

                std::string source;
                std::ifstream file(path, std::ios::binary);
                file.seekg(0, std::ios::end);
                source.resize(file.tellg());
                file.seekg(0, std::ios::beg);

                file.read(source.data(), source.capacity());
                file.close();

                std::string path_str = path.string();
                auto main_lexer = std::make_shared<lavi::lang::lexer>(std::move(path_str), std::move(source));
                lavi::lang::lexer& l = *main_lexer;
                l.tokenize();

                {
            
                    lavi::lang::preprocessor preprocessor;
                    preprocessor.process(path_str, l);
            
                    lavi::lang::parser p;
                    root_node = p.parse_all(l);
                }

                create_builtin_libs();
        
                interpreter->main_lexer = &l;
                interpreter->main_lexer_owner = std::move(main_lexer);

                for(int i = 0; i < argc; i++) {
                    interpreter->args.push_back(argv[i]);
                }

                interpreter->input_file_path = path;
                std::shared_ptr<lavi::lang::object> ret = interpreter->execute(root_node);
        
                return ret;
            }

            bool responds_to(lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object> object, std::string_view function_name)
            {
                if(!object) {
                    object = lavi::lang::api::to_object(interpreter, nullptr);
                }

                auto klass = object->klass;

                while(klass) {
                    if(klass->functions.find(function_name) != klass->functions.end()) {
                        return true;
                    }
                    klass = klass->base;
                }

                return false;
            }

            std::shared_ptr<lavi::lang::object> call(
                lavi::lang::interpreter* interpreter,
                std::string_view function_name,
                std::shared_ptr<lavi::lang::object> object,
                std::vector<std::shared_ptr<lavi::lang::object>> positional_params,
                std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params,
                lavi::lang::native_block block
            )
            {
                if(object) {
                    interpreter->push_context_with_object(object);
                } else {
                    interpreter->push_context();
                }

                if(positional_params.empty() && named_params.empty()) {
                    auto variable_it = interpreter->current_context->variables.find(function_name);

                    if(variable_it != interpreter->current_context->variables.end()) {
                        interpreter->pop_context();

                        return variable_it->second;
                    }
                }

                interpreter->current_context->positional_params = std::move(positional_params);
                interpreter->current_context->named_params = std::move(named_params);
                interpreter->current_context->given_native_block = std::move(block);

                std::shared_ptr<lavi::lang::function> function = nullptr;

                auto run_it = interpreter->current_context->functions.find(function_name);

                if(run_it != interpreter->current_context->functions.end())
                {
                    function = run_it->second;
                } else if(interpreter->current_context->klass)
                {
                    auto run_it = interpreter->current_context->klass->functions.find(function_name);

                    if(run_it != interpreter->current_context->klass->functions.end()) {
                        function = run_it->second;
                    }
                }

                if(!function) {
                    auto run_it = interpreter->global_context->functions.find(function_name);

                    if(run_it != interpreter->global_context->functions.end()) {
                        function = run_it->second;
                    }
                }

                if(!function) {
                    if(interpreter->current_context->self) {
                        throw std::runtime_error("function '" + std::string(function_name) + "' is not defined in object of type " + std::string(interpreter->current_context->self->klass->name));
                    } else if(interpreter->current_context->klass) {
                        throw std::runtime_error("function '" + std::string(function_name) + "' is not defined in class " + std::string(interpreter->current_context->klass->name));
                    } else {
                        throw std::runtime_error("function '" + std::string(function_name) + "' is not defined in current context");
                    }
                }

                std::shared_ptr<lavi::lang::object> ret = nullptr;

                for(size_t i = interpreter->current_context->positional_params.size(); i < function->positional_params.size(); i++) {
                    const auto& default_value_node = function->positional_params[i].default_value_node;

                    if(default_value_node.is_undefined()) {
                        break;
                    }

                    interpreter->current_context->positional_params.push_back(interpreter->execute(default_value_node));
                }

                // The default init forwards the parameters, so they are checked by the init of the base
                const bool checked_by_base = function == default_init() && interpreter->current_context->self->base_instance;

                if(!checked_by_base && function->positional_params.size() != interpreter->current_context->positional_params.size()) {
                    throw std::runtime_error("function '" + std::string(function_name) + "' expects " + std::to_string(function->positional_params.size()) + " positional parameters, but " + std::to_string(interpreter->current_context->positional_params.size()) + " were given");
                }

                for(const auto& param : function->named_params) {
                    if(!param.default_value_node.is_undefined() && !interpreter->current_context->named_params.count(param.name)) {
                        interpreter->current_context->named_params[param.name] = interpreter->execute(param.default_value_node);
                    }
                }

                interpreter->current_context->use_lexical_context_of(*function);

                if(function->block_ast.childrens().size()) {

                    for(size_t i = 0; i < function->positional_params.size(); i++) {
                        interpreter->current_context->set_parameter(function->positional_params[i].name, interpreter->current_context->positional_params[i]);
                    }

                    for(auto& [name, value] : interpreter->current_context->named_params) {
                        interpreter->current_context->set_parameter(name, value);
                    }

                    const lavi::lang::parser::ast_node* block;

                    if(function->block_ast.type() == lavi::lang::parser::ast_node_type::ast_node_context) {
                        block = &function->block_ast;
                    } else {
                        block = function->block_ast.block();
                    }

                    ret = interpreter->execute_inline(*block);
                } else if(function->native_function) {
                    ret = function->native_function(interpreter);
                }

                interpreter->pop_context();

                return ret;
            }

            std::shared_ptr<lavi::lang::object> call(
                lavi::lang::interpreter* interpreter,
                std::string_view function_name,
                std::initializer_list<std::shared_ptr<lavi::lang::object>> positional_params,
                std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params
            )
            {
                std::shared_ptr<lavi::lang::object> object = nullptr;

                const auto& source_code = load(interpreter, std::string(function_name), std::string(function_name));
                const auto& node = source_code.childrens().front();

                const lavi::lang::parser::ast_node* object_node = node.child_from_type(lavi::lang::parser::ast_node_type::ast_node_fn_object);

                if(object_node) {
                    object = interpreter->execute(object_node->childrens().front());
                }

                switch(node.type())
                {
                    // declname interpreted as a function call with no parameters
                    case lavi::lang::parser::ast_node_type::ast_node_declname:
                        function_name = node.token().content;
                    break;
                    default:
                        function_name = node.decname();
                    break;
                }

                return call(interpreter, function_name, object, std::move(positional_params), std::move(named_params));
            }

            std::shared_ptr<lavi::lang::object> yield(
                lavi::lang::interpreter* interpreter,
                std::vector<std::shared_ptr<lavi::lang::object>> position_params,
                std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params
            )
            {
                auto* block = interpreter->current_context->given_block;

                if(!block && interpreter->current_context->given_native_block) {
                    return interpreter->execute_native_block(
                        interpreter->current_context->given_native_block,
                        std::move(position_params)
                    );
                }

                if(!block) {
                    throw std::runtime_error("No block given to yield to");
                }

                auto ctx = std::make_shared<lavi::lang::interpreter_context>();
                ctx->is_block_context = true;
                ctx->lexical_parent = interpreter->current_context->given_block_lexical_context;
                interpreter->stack.push_back(ctx);
                interpreter->update_current_context();

                auto fn_params_definition_node = block->child_from_type(lavi::lang::parser::ast_node_type::ast_node_fn_params);

                if(fn_params_definition_node) {
                    for(size_t i = 0; i < position_params.size(); ++i)
                    {
                        if(i >= fn_params_definition_node->childrens().size()) {
                            break;
                        }

                        auto* param_node = &fn_params_definition_node->childrens()[i];

                        interpreter->current_context->set_parameter(std::string(param_node->token().content), position_params[i]);
                    }
                }

                std::shared_ptr<lavi::lang::object> ret = interpreter->execute(*block->block());

                interpreter->pop_context();

                return ret;
            }

            std::shared_ptr<lavi::lang::object> new_object(
                lavi::lang::interpreter* interpreter,
                std::shared_ptr<lavi::lang::klass> klass,
                std::vector<std::shared_ptr<lavi::lang::object>> positional_params,
                std::map<std::string, std::shared_ptr<lavi::lang::object>, std::less<>> named_params
            )
            {
                auto obj = object::instantiate(interpreter, klass);

                auto current_initialization = obj;

                while(current_initialization->klass->base) {
                    auto base = object::instantiate(interpreter, current_initialization->klass->base);

                    current_initialization->base_instance = base;
                    current_initialization = base;
                }

                auto init_it = klass->instance_functions.find("init");

                if(init_it != klass->instance_functions.end()) {
                    call(interpreter, "init", obj, std::move(positional_params), std::move(named_params));
                } else {
                    // Default constructor

                    if(obj->klass->base) {
                        call(interpreter, "init", obj->base_instance, std::move(positional_params), std::move(named_params));
                    }
                }

                return obj;
            }

            bool is_truthy(lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object> obj)
            {
                if(!obj) {
                    return false;
                }

                return obj->klass != lavi::lang::false_class && obj->klass != lavi::lang::null_class;
            }

            bool is_a(lavi::lang::interpreter* interpreter, std::shared_ptr<lavi::lang::object> obj, std::shared_ptr<lavi::lang::klass> klass)
            {
                auto current_cls = obj->klass;

                while(current_cls) {
                    if(current_cls == klass) {
                        return true;
                    }
                    current_cls = current_cls->base;
                }

                return false;
            }

            lavi::lang::parser::ast_node& load(
                lavi::lang::interpreter* interpreter,
                std::string path_or_key,
                std::string source_code
            )
            {
                if(auto it = node_cache.find(path_or_key); it != node_cache.end()) {
                    return it->second;
                }

                // Yes, the cache is kept alive during the execution of the program
                lavi::lang::lexer lexer(path_or_key, std::move(source_code));

                lexer.tokenize();

                // It is null when nothing was evaluated yet
                if(interpreter->main_lexer) {
                    for(const auto& include : interpreter->main_lexer->includes()) {
                        lexer.include_from_parent(include);
                    }
                }

                lavi::lang::preprocessor preprocessor;
                preprocessor.process(source_code, lexer);

                lavi::lang::parser p;
                auto node = p.parse_all(lexer);

                return node_cache[path_or_key] = std::move(node);
            }
        };
    }; // namespace lang
};