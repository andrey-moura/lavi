#pragma once

#include <cstdint>

namespace lavi
{
    namespace lang
    {
        /// @brief The C++ type of the value of an Integer.
        /// Always use it to read or create an Integer, such as object->as<lavi::lang::int_t>().
        using int_t = int64_t;
    }
}
