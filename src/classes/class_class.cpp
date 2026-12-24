#include "lavi/lang/object.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/api.hpp"

void create_class_class()
{
    lavi::lang::class_class = lavi::lang::klass::create_builtin("Class");

    lavi::lang::class_class->instance_functions["init"] = std::make_shared<lavi::lang::function>("init", std::initializer_list<std::string>{ "class_name" }, [](lavi::lang::interpreter* interpreter) {
        auto object = interpreter->current_context->self;
        auto& params = interpreter->current_context->positional_params;
        if(params.size() == 1) {
            const std::string& class_name = params[0]->as<std::string>();

            auto klass = interpreter->find_class(class_name);

            if(!klass) {
                throw std::runtime_error("class " + class_name + " not found");
            }

            object->variables["name"] = params[0];
            object->set_native<std::shared_ptr<lavi::lang::klass>>(klass);
        } else {
            // Called from interpreter
            object->variables["name"] = lavi::lang::api::to_object(interpreter, object->as<std::shared_ptr<lavi::lang::klass>>()->name);
        }
        return nullptr;
    });

    // Class.create(name, extends: base) do ... end
    // The class is only returned, it is not found by its name. So, it never replaces another class.
    lavi::lang::class_class->functions["create"] = std::make_shared<lavi::lang::function>("create", std::initializer_list<std::string>{ "name" }, [](lavi::lang::interpreter* interpreter) {
        auto& context = interpreter->current_context;
        const auto& name = context->positional_params[0];

        if(name->klass != lavi::lang::string_class) {
            throw lavi::lang::exception(
                interpreter,
                "The name of a class must be a String, but it is a " + name->klass->name,
                lavi::lang::type_error_class
            );
        }

        std::shared_ptr<lavi::lang::klass> base;
        auto base_it = context->named_params.find("extends");

        if(base_it != context->named_params.end()) {
            if(!base_it->second || base_it->second->klass != lavi::lang::class_class) {
                throw lavi::lang::exception(
                    interpreter,
                    "The base of a class must be a Class",
                    lavi::lang::type_error_class
                );
            }

            base = base_it->second->as<std::shared_ptr<lavi::lang::klass>>();
        }

        auto klass = lavi::lang::klass::create(name->as<std::string>());
        klass->is_defined = true;

        if(base) {
            klass->base = base;
            base->deriveds.push_back(klass);
        }

        if(context->given_block) {
            interpreter->define_class_body(klass, *context->given_block->block());
        }

        return lavi::lang::api::to_object(interpreter, klass);
    });
}