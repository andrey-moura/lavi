#include "lavi/lang/lang.hpp"
#include "lavi/lang/api.hpp"
#include "lavi/lang/interpreter.hpp"
#include "lavi/lang/error.hpp"

// The strings are copied, because functions such as lower! change the object, and the key would not be found anymore.
static std::shared_ptr<lavi::lang::object> copy_key(const std::shared_ptr<lavi::lang::object>& key)
{
    if(key->klass == lavi::lang::string_class) {
        return key->native_copy();
    }

    return key;
}

void create_hash_class()
{
    lavi::lang::hash_class = lavi::lang::klass::create_builtin("Hash");

        lavi::lang::hash_class->instance_functions["present?"] = std::make_shared<lavi::lang::function>("present?", [](lavi::lang::interpreter* interpreter) {
            const auto& value = interpreter->current_context->self->as<lavi::lang::hash>();

            if(value.empty()) {
                return lavi::lang::api::to_object(interpreter, false);
            }

            return lavi::lang::api::to_object(interpreter, true);
        });

        lavi::lang::hash_class->instance_functions["[]"] = std::make_shared<lavi::lang::function>("[]", std::initializer_list<std::string>{"key"}, [](lavi::lang::interpreter* interpreter) {
            std::shared_ptr<lavi::lang::object> key = interpreter->current_context->positional_params[0];

            auto& hash = interpreter->current_context->self->as<lavi::lang::hash>();

            auto obj = hash.get(key);

            return obj;
        });

        lavi::lang::hash_class->instance_functions["[]="] = std::make_shared<lavi::lang::function>("[]=", std::initializer_list<std::string>{"key", "value"}, [](lavi::lang::interpreter* interpreter) {
            const auto& params = interpreter->current_context->positional_params;

            auto key = copy_key(params[0]);
            // A copy too, as in Array#push
            auto value = params[1]->native_copy();

            interpreter->current_context->self->as<lavi::lang::hash>().set(key, value);

            return value;
        });

        lavi::lang::hash_class->instance_functions["keys"] = std::make_shared<lavi::lang::function>("keys", [](lavi::lang::interpreter* interpreter) {
            const auto& hash = interpreter->current_context->self->as<lavi::lang::hash>();

            std::vector<std::shared_ptr<lavi::lang::object>> keys;
            keys.reserve(hash.keys.size());

            for(const auto& key : hash.keys) {
                keys.push_back(copy_key(key));
            }

            return lavi::lang::api::to_object(interpreter, std::move(keys));
        });

        lavi::lang::hash_class->instance_functions["to_string"] = std::make_shared<lavi::lang::function>("to_string", [](lavi::lang::interpreter* interpreter) {
            std::string result = "{";
            auto& hash = interpreter->current_context->self->as<lavi::lang::hash>();
            result.reserve(hash.keys.size() * 25);
            for(auto& key : hash.keys) {
                if(result.size() > 1) {
                    result += ", ";
                }
                auto value = hash.get(key);
                result += lavi::lang::api::call(interpreter, "to_string", key)->as<std::string>();
                result += ": ";
                result += lavi::lang::api::call(interpreter, "inspect", value)->as<std::string>();
            }
            result += "}";
            return lavi::lang::api::to_object(interpreter, std::move(result));
        });
}