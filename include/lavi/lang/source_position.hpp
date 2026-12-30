#pragma once

#include <cstddef>
#include <memory>
#include <source_location>
#include <string>

#include "lavi/lang/export.hpp"
#include "lavi/lang/lexer.hpp"

namespace lavi {
  namespace lang {
    class interpreter;
    class object;

    /// @brief Where a class or a function is defined, in C++ or in Lavi.
    class source_position
    {
    public:
      source_position() = default;

      source_position(const std::source_location& location)
        : native_file_name(location.file_name()), m_line(location.line()) {
      }

      source_position(const lavi::lang::lexer::token& token)
        : lavi_file_name(token.file_name), m_line(token.start.line + 1) {
      }

      /// @brief The path of the file, always with '/'. The files of Lavi itself are relative to the root of the project.
      /// @return The path. It is empty when the position is not known.
      LAVI_EXPORT_SYMBOL std::string file_name() const;

      /// @brief The line, starting at 1. It is 0 when the position is not known.
      size_t line() const { return m_line; }

      /// @brief Convert the position to a Lavi object.
      /// @return A Hash with the file and the line, or null when the position is not known.
      LAVI_EXPORT_SYMBOL std::shared_ptr<lavi::lang::object> to_object(lavi::lang::interpreter* interpreter) const;
    private:
      // It is in the executable, so it lives until the end of the program
      const char* native_file_name = nullptr;
      std::shared_ptr<std::string> lavi_file_name;
      size_t m_line = 0;
    };
  }
}
