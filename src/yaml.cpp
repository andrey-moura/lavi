#include "lavi/lang/yaml.hpp"

#include <regex>
#include <stdexcept>

using yaml_value = lavi::lang::yaml_value;
using yaml_value_type = lavi::lang::yaml_value::yaml_value_type;

static bool is_blank(char character)
{
    return character == ' ' || character == '\t';
}

static void discard_blanks(std::string_view& text)
{
    while(text.size() && is_blank(text.front())) {
        text.remove_prefix(1);
    }
}

static std::runtime_error syntax_error(size_t line, const std::string& message)
{
    return std::runtime_error("Invalid YAML at line " + std::to_string(line) + ": " + message);
}

// After a quoted value or a flow sequence, only blanks and a comment are allowed.
static void expect_end_of_line(std::string_view rest, size_t line)
{
    discard_blanks(rest);

    if(rest.size() && rest.front() != '#') {
        throw syntax_error(line, "unexpected '" + std::string(rest) + "' after the value");
    }
}

// A single quoted value, in which '' is a quote. Removes the value from text.
static std::string parse_single_quoted(std::string_view& text, size_t line)
{
    std::string value;

    // Opening quote
    text.remove_prefix(1);

    while(true) {
        if(text.empty()) {
            throw syntax_error(line, "missing the closing quote (')");
        }

        char character = text.front();
        text.remove_prefix(1);

        if(character == '\'') {
            if(text.size() && text.front() == '\'') {
                value += '\'';
                text.remove_prefix(1);
                continue;
            }

            return value;
        }

        value += character;
    }
}

// A double quoted value, with the escape sequences \", \\, \/, \n, \t, \r and \0. Removes the value from text.
static std::string parse_double_quoted(std::string_view& text, size_t line)
{
    std::string value;

    // Opening quote
    text.remove_prefix(1);

    while(true) {
        if(text.empty()) {
            throw syntax_error(line, "missing the closing quote (\")");
        }

        char character = text.front();
        text.remove_prefix(1);

        if(character == '"') {
            return value;
        }

        if(character != '\\') {
            value += character;
            continue;
        }

        if(text.empty()) {
            throw syntax_error(line, "missing the closing quote (\")");
        }

        char escaped = text.front();
        text.remove_prefix(1);

        switch(escaped) {
            case '"':
            case '\\':
            case '/':
                value += escaped;
                break;
            case 'n':
                value += '\n';
                break;
            case 't':
                value += '\t';
                break;
            case 'r':
                value += '\r';
                break;
            case '0':
                value += '\0';
                break;
            default:
                throw syntax_error(line, std::string("unknown escape sequence '\\") + escaped + "'");
        }
    }
}

// The type of a plain scalar, as in the core schema of YAML 1.2, with decimal numbers only.
static yaml_value_type plain_type(const std::string& value)
{
    static const std::regex integer("[-+]?[0-9]+");
    static const std::regex floating("[-+]?(\\.[0-9]+|[0-9]+(\\.[0-9]*)?)([eE][-+]?[0-9]+)?|[-+]?\\.(inf|Inf|INF)|\\.(nan|NaN|NAN)");

    if(value == "null" || value == "Null" || value == "NULL" || value == "~") {
        return yaml_value_type::null;
    }

    if(value == "true" || value == "True" || value == "TRUE" || value == "false" || value == "False" || value == "FALSE") {
        return yaml_value_type::boolean;
    }

    if(std::regex_match(value, integer)) {
        return yaml_value_type::integer;
    }

    if(std::regex_match(value, floating)) {
        return yaml_value_type::floating;
    }

    return yaml_value_type::string;
}

static yaml_value plain_value(std::string text)
{
    yaml_value value;
    value.type = plain_type(text);

    if(value.type == yaml_value_type::boolean) {
        // 'True' and 'TRUE' as 'true'
        value.value = text.front() == 't' || text.front() == 'T' ? "true" : "false";
    } else if(value.type != yaml_value_type::null) {
        value.value = std::move(text);
    }

    return value;
}

// Throws for the indicators which start a feature that is not supported, or which cannot start a plain value.
static void check_plain_start(std::string_view text, size_t line)
{
    switch(text.front()) {
        case '{':
            throw syntax_error(line, "flow mappings are not supported");
        case '|':
        case '>':
            throw syntax_error(line, "block scalars are not supported");
        case '&':
        case '*':
        case '!':
            throw syntax_error(line, "anchors, aliases and tags are not supported");
        case '?':
            if(text.size() == 1 || is_blank(text[1])) {
                throw syntax_error(line, "complex keys are not supported");
            }
            break;
        case '-':
            if(text.size() == 1 || is_blank(text[1])) {
                throw syntax_error(line, "a sequence item must start a new line");
            }
            break;
        case ']':
        case '}':
        case ',':
        case '%':
        case '@':
        case '`':
            throw syntax_error(line, std::string("a plain value cannot start with '") + text.front() + "'");
    }
}

// A plain value of a block ends at the end of the line or at a comment, which starts with '#' after a blank.
static std::string parse_plain(std::string_view text, size_t line)
{
    check_plain_start(text, line);

    size_t size = 0;

    while(size < text.size()) {
        if(text[size] == '#' && size > 0 && is_blank(text[size - 1])) {
            break;
        }

        size++;
    }

    std::string_view value = text.substr(0, size);

    while(value.size() && is_blank(value.back())) {
        value.remove_suffix(1);
    }

    if(value.find(": ") != std::string_view::npos || value.find(":\t") != std::string_view::npos || value.back() == ':') {
        throw syntax_error(line, "a mapping cannot start in the value of '" + std::string(value) + "'");
    }

    return std::string(value);
}

static yaml_value parse_flow_sequence(std::string_view& text, size_t line);

// An item of a flow sequence. Removes the item from text.
static yaml_value parse_flow_item(std::string_view& text, size_t line)
{
    yaml_value value;

    switch(text.front()) {
        case '[':
            return parse_flow_sequence(text, line);
        case '\'':
            value.type = yaml_value_type::string;
            value.value = parse_single_quoted(text, line);
            return value;
        case '"':
            value.type = yaml_value_type::string;
            value.value = parse_double_quoted(text, line);
            return value;
    }

    check_plain_start(text, line);

    // A plain item ends at ',' or ']'
    size_t size = 0;

    while(size < text.size() && text[size] != ',' && text[size] != ']') {
        if(text[size] == '[' || text[size] == '{' || text[size] == '}') {
            throw syntax_error(line, std::string("unexpected '") + text[size] + "' in the flow sequence");
        }

        if(text[size] == '#' && size > 0 && is_blank(text[size - 1])) {
            throw syntax_error(line, "missing the closing bracket (])");
        }

        size++;
    }

    std::string_view item = text.substr(0, size);
    text.remove_prefix(size);

    while(item.size() && is_blank(item.back())) {
        item.remove_suffix(1);
    }

    if(item.find(": ") != std::string_view::npos || item.back() == ':') {
        throw syntax_error(line, "flow mappings are not supported");
    }

    return plain_value(std::string(item));
}

// A flow sequence in a single line, such as '[1, 'two', [3]]'. Removes the sequence from text.
static yaml_value parse_flow_sequence(std::string_view& text, size_t line)
{
    yaml_value sequence;
    sequence.type = yaml_value_type::sequence;

    // Opening bracket
    text.remove_prefix(1);

    while(true) {
        discard_blanks(text);

        if(text.empty()) {
            throw syntax_error(line, "missing the closing bracket (])");
        }

        // Empty sequence, or after a trailing comma
        if(text.front() == ']') {
            text.remove_prefix(1);
            return sequence;
        }

        if(text.front() == ',') {
            throw syntax_error(line, "missing an item before ','");
        }

        sequence.items.push_back(parse_flow_item(text, line));

        discard_blanks(text);

        if(text.empty()) {
            throw syntax_error(line, "missing the closing bracket (])");
        }

        if(text.front() == ',') {
            text.remove_prefix(1);
        } else if(text.front() != ']') {
            throw syntax_error(line, std::string("expected ',' or ']', got '") + text.front() + "'");
        }
    }
}

// A value in the same line of its key or of its '-'.
static yaml_value parse_inline_value(std::string_view text, size_t line)
{
    yaml_value value;

    switch(text.front()) {
        case '[':
            value = parse_flow_sequence(text, line);
            expect_end_of_line(text, line);
            return value;
        case '\'':
            value.type = yaml_value_type::string;
            value.value = parse_single_quoted(text, line);
            expect_end_of_line(text, line);
            return value;
        case '"':
            value.type = yaml_value_type::string;
            value.value = parse_double_quoted(text, line);
            expect_end_of_line(text, line);
            return value;
    }

    return plain_value(parse_plain(text, line));
}

// A line which is not empty nor a comment, without the indentation.
struct yaml_line
{
    size_t number;
    size_t indent;
    std::string_view text;
};

static bool is_sequence_item(std::string_view text)
{
    return text.front() == '-' && (text.size() == 1 || is_blank(text[1]));
}

// The position of the ':' of 'key: value', or npos when the line is not a mapping entry.
static size_t mapping_colon(std::string_view text)
{
    if(text.front() == '\'' || text.front() == '"' || text.front() == '[' || text.front() == '{') {
        return std::string_view::npos;
    }

    for(size_t index = 0; index < text.size(); index++) {
        if(text[index] == '#' && index > 0 && is_blank(text[index - 1])) {
            return std::string_view::npos;
        }

        if(text[index] == ':' && (index + 1 == text.size() || is_blank(text[index + 1]))) {
            return index;
        }
    }

    return std::string_view::npos;
}

// Parses the block structure of the lines, nested by indentation.
class block_parser
{
public:
    block_parser(std::vector<yaml_line> lines) : m_lines(std::move(lines)) {}
public:
    yaml_value parse_document()
    {
        if(m_lines.empty()) {
            yaml_value value;
            value.type = yaml_value_type::mapping;
            return value;
        }

        yaml_value value = parse_block(m_lines.front().indent);

        // A line less indented than the first one
        if(m_current < m_lines.size()) {
            throw syntax_error(m_lines[m_current].number, "unexpected indentation");
        }

        return value;
    }
private:
    std::vector<yaml_line> m_lines;
    size_t m_current = 0;
private:
    bool has_line() const
    {
        return m_current < m_lines.size();
    }

    // The mapping or sequence which starts in the current line, with all the lines with the indent.
    yaml_value parse_block(size_t indent)
    {
        yaml_value value;

        if(is_sequence_item(m_lines[m_current].text)) {
            value = parse_sequence(indent);
        } else {
            value = parse_mapping(indent);
        }

        if(has_line()) {
            const yaml_line& line = m_lines[m_current];

            if(line.indent > indent) {
                throw syntax_error(line.number, "unexpected indentation");
            }

            if(line.indent == indent) {
                if(value.type == yaml_value_type::sequence) {
                    throw syntax_error(line.number, "expected a sequence item ('- value'), got '" + std::string(line.text) + "'");
                }

                throw syntax_error(line.number, "expected 'key: value', got '" + std::string(line.text) + "'");
            }
        }

        return value;
    }

    yaml_value parse_sequence(size_t indent)
    {
        yaml_value sequence;
        sequence.type = yaml_value_type::sequence;

        while(has_line() && m_lines[m_current].indent == indent && is_sequence_item(m_lines[m_current].text)) {
            yaml_line& line = m_lines[m_current];
            std::string_view rest = line.text.substr(1);
            size_t blanks = rest.size();

            discard_blanks(rest);
            blanks -= rest.size();

            if(rest.empty() || rest.front() == '#') {
                m_current++;
                sequence.items.push_back(parse_nested(indent, false));
                continue;
            }

            // '- key: value' and '- - value' start a block in the column after the '-'
            if(is_sequence_item(rest) || mapping_colon(rest) != std::string_view::npos) {
                line.indent = indent + 1 + blanks;
                line.text = rest;
                sequence.items.push_back(parse_block(line.indent));
                continue;
            }

            sequence.items.push_back(parse_inline_value(rest, line.number));
            m_current++;
        }

        return sequence;
    }

    yaml_value parse_mapping(size_t indent)
    {
        yaml_value mapping;
        mapping.type = yaml_value_type::mapping;

        while(has_line() && m_lines[m_current].indent == indent && !is_sequence_item(m_lines[m_current].text)) {
            const yaml_line& line = m_lines[m_current];
            size_t colon = mapping_colon(line.text);

            if(colon == std::string_view::npos) {
                if(line.text.find(':') != std::string_view::npos) {
                    throw syntax_error(line.number, "expected a blank after ':'");
                }

                throw syntax_error(line.number, "expected 'key: value', got '" + std::string(line.text) + "'");
            }

            std::string_view key = line.text.substr(0, colon);

            while(key.size() && is_blank(key.back())) {
                key.remove_suffix(1);
            }

            if(key.empty()) {
                throw syntax_error(line.number, "missing the key before ':'");
            }

            for(const auto& entry : mapping.entries) {
                if(entry.first == key) {
                    throw syntax_error(line.number, "duplicated key '" + std::string(key) + "'");
                }
            }

            std::string_view rest = line.text.substr(colon + 1);
            discard_blanks(rest);

            yaml_value value;

            if(rest.empty() || rest.front() == '#') {
                m_current++;
                value = parse_nested(indent, true);
            } else {
                value = parse_inline_value(rest, line.number);
                m_current++;
            }

            mapping.entries.emplace_back(std::string(key), std::move(value));
        }

        return mapping;
    }

    // The block in the lines after a key or a '-' without a value, which is more indented than the parent. A
    // sequence of a mapping value can have the same indent of the key. Without a block, the value is null.
    yaml_value parse_nested(size_t parent_indent, bool allow_sequence_with_same_indent)
    {
        if(has_line()) {
            const yaml_line& line = m_lines[m_current];

            if(line.indent > parent_indent) {
                return parse_block(line.indent);
            }

            if(allow_sequence_with_same_indent && line.indent == parent_indent && is_sequence_item(line.text)) {
                return parse_sequence(parent_indent);
            }
        }

        return yaml_value();
    }
};

lavi::lang::yaml lavi::lang::yaml::parse(std::string_view source)
{
    std::vector<yaml_line> lines;
    size_t line_number = 0;

    while(source.size()) {
        line_number++;

        size_t line_end = source.find('\n');
        std::string_view text = source.substr(0, line_end);

        source.remove_prefix(line_end == std::string_view::npos ? source.size() : line_end + 1);

        if(text.size() && text.back() == '\r') {
            text.remove_suffix(1);
        }

        size_t indent = 0;

        while(indent < text.size() && text[indent] == ' ') {
            indent++;
        }

        text.remove_prefix(indent);

        std::string_view content = text;
        discard_blanks(content);

        // Empty lines and comments
        if(content.empty() || content.front() == '#') {
            continue;
        }

        if(text.front() == '\t') {
            throw syntax_error(line_number, "tabs are not allowed in the indentation");
        }

        while(text.size() && is_blank(text.back())) {
            text.remove_suffix(1);
        }

        lines.push_back({ line_number, indent, text });
    }

    yaml result;
    result.m_root = block_parser(std::move(lines)).parse_document();

    return result;
}

lavi::lang::yaml lavi::lang::yaml::parse(std::string source)
{
    // The values are copied, so the source is not kept
    return parse(std::string_view(source));
}
