#include <vector>
#include <map>
#include <string>
#include <string_view>
#include <memory>
#include <utility>

namespace lavi
{
    namespace lang
    {
        class object;
        struct yaml_value
        {
            enum class yaml_value_type {
                // A quoted value, or a plain value which is not of the other types
                string,
                // A plain decimal integer, such as '42' or '-1'
                integer,
                // A plain decimal floating point number, such as '1.5', '-2e3', '.inf' or '.nan'
                floating,
                // A plain 'true' or 'false'
                boolean,
                // An empty value, such as 'key:' or 'key: # comment', or a plain 'null' or '~'
                null,
                sequence,
                mapping
            } type = yaml_value_type::null;
            // The scalar, without the quotes and with the escape sequences replaced
            std::string value;
            // The items of a sequence
            std::vector<yaml_value> items;
            // The entries of a mapping, in the order of the source
            std::vector<std::pair<std::string, yaml_value>> entries;
        };
        class yaml
        {
        public:
            /// @brief Parses a block mapping or sequence, nested by indentation with spaces. The values are plain,
            /// single quoted or double quoted scalars, flow sequences (such as '[1, 2]') or nested blocks.
            /// @throws std::runtime_error When the source has invalid syntax, with the line of the error.
            static yaml parse(std::string_view source);
            static yaml parse(std::string source);
        private:
            yaml_value m_root;
        public:
            /// @brief The mapping or sequence of the document. An empty document is an empty mapping.
            const yaml_value& root() const { return m_root; }
        };
    }
};
