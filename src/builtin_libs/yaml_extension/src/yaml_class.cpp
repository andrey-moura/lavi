#include "lavi/lang/yaml.hpp"
#include "lavi/lang/hash.hpp"

#include "lavi/lang/api.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/exception.hpp"

#include <cerrno>
#include <cstdlib>
#include <limits>

// Mappings are converted to Hash (with String keys), sequences to Array, integers to Integer, floating point
// numbers to Double and booleans to true and false.
static std::shared_ptr<lavi::lang::object> yaml_to_object(lavi::lang::interpreter* interpreter, const lavi::lang::yaml_value& value)
{
    using yaml_value_type = lavi::lang::yaml_value::yaml_value_type;

    switch(value.type)
    {
        case yaml_value_type::string:
            return lavi::lang::api::to_object(interpreter, value.value);
        case yaml_value_type::integer: {
            errno = 0;
            long long integer = std::strtoll(value.value.c_str(), nullptr, 10);

            if(errno == ERANGE || integer < std::numeric_limits<int>::min() || integer > std::numeric_limits<int>::max()) {
                throw lavi::lang::exception(interpreter, "The YAML integer " + value.value + " is out of the range of Integer", lavi::lang::runtime_error_class);
            }

            return lavi::lang::api::to_object(interpreter, static_cast<int>(integer));
        }
        case yaml_value_type::floating: {
            std::string_view text = value.value;
            double sign = 1.0;

            if(text.front() == '-' || text.front() == '+') {
                sign = text.front() == '-' ? -1.0 : 1.0;
                text.remove_prefix(1);
            }

            // '.inf' and '.nan'
            if(text.size() == 4 && text.front() == '.' && (text[1] == 'i' || text[1] == 'I')) {
                return lavi::lang::api::to_object(interpreter, sign * std::numeric_limits<double>::infinity());
            }

            if(text.size() == 4 && text.front() == '.' && (text[1] == 'n' || text[1] == 'N')) {
                return lavi::lang::api::to_object(interpreter, std::numeric_limits<double>::quiet_NaN());
            }

            return lavi::lang::api::to_object(interpreter, std::strtod(value.value.c_str(), nullptr));
        }
        case yaml_value_type::boolean:
            return lavi::lang::api::to_object(interpreter, value.value == "true");
        case yaml_value_type::null:
            return lavi::lang::object::instantiate(interpreter, lavi::lang::null_class);
        case yaml_value_type::sequence: {
            std::vector<std::shared_ptr<lavi::lang::object>> items;

            for(const auto& item : value.items) {
                items.push_back(yaml_to_object(interpreter, item));
            }

            return lavi::lang::api::to_object(interpreter, std::move(items));
        }
        case yaml_value_type::mapping: {
            lavi::lang::hash hash(interpreter);

            for(const auto& entry : value.entries) {
                hash.set(lavi::lang::api::to_object(interpreter, entry.first), yaml_to_object(interpreter, entry.second));
            }

            return lavi::lang::api::to_object(interpreter, std::move(hash));
        }
    }

    throw std::runtime_error("invalid YAML value type");
}

std::shared_ptr<lavi::lang::klass> create_yaml_class()
{
    auto yaml_class = lavi::lang::klass::create_builtin("YAML");

    yaml_class->functions["parse"] = std::make_shared<lavi::lang::function>("parse", std::initializer_list<std::string>{ "what" }, [yaml_class](lavi::lang::interpreter* interpreter) {
        std::string content;

        auto& what_object = interpreter->current_context->positional_params[0];

        if(what_object->klass == lavi::lang::path_class) {
            content = lavi::lang::api::call(interpreter, "File.read", { what_object })->as<std::string>();
        } else if(what_object->klass == lavi::lang::string_class) {
            content = what_object->as<std::string>();
        } else {
            content = lavi::lang::api::call(interpreter, "to_string", what_object)->as<std::string>();
        }

        lavi::lang::yaml yaml;

        try {
            yaml = lavi::lang::yaml::parse(content);
        } catch(const std::runtime_error& error) {
            throw lavi::lang::exception(interpreter, error.what(), lavi::lang::runtime_error_class);
        }

        return yaml_to_object(interpreter, yaml.root());
    });

    return yaml_class;
}