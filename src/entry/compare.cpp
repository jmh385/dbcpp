#pragma once
#include <stdexcept>
#include <string>
#include <type_traits>
#include <variant>
#include "variant.cpp"

namespace entry
{
    // Returns -1, 0 or 1. Int and double compare numerically; any other
    // mismatch between the two variants is an error.
    inline int compare_values(const ValueType &left, const ValueType &right)
    {
        const bool left_numeric = std::holds_alternative<int>(left) || std::holds_alternative<double>(left);
        const bool right_numeric = std::holds_alternative<int>(right) || std::holds_alternative<double>(right);
        if (left_numeric && right_numeric)
        {
            const double left_number = std::holds_alternative<int>(left)
                                           ? static_cast<double>(std::get<int>(left))
                                           : std::get<double>(left);
            const double right_number = std::holds_alternative<int>(right)
                                            ? static_cast<double>(std::get<int>(right))
                                            : std::get<double>(right);
            if (left_number < right_number)
            {
                return -1;
            }
            if (right_number < left_number)
            {
                return 1;
            }
            return 0;
        }

        if (left.index() != right.index())
        {
            throw std::invalid_argument("Cannot compare values of incompatible types");
        }

        if (const int *left_int = std::get_if<int>(&left))
        {
            const int right_int = std::get<int>(right);
            return *left_int < right_int ? -1 : (*left_int > right_int ? 1 : 0);
        }
        if (const double *left_double = std::get_if<double>(&left))
        {
            const double right_double = std::get<double>(right);
            return *left_double < right_double ? -1 : (*left_double > right_double ? 1 : 0);
        }
        if (const bool *left_bool = std::get_if<bool>(&left))
        {
            const bool right_bool = std::get<bool>(right);
            return *left_bool == right_bool ? 0 : (*left_bool ? 1 : -1);
        }
        if (const std::string *left_string = std::get_if<std::string>(&left))
        {
            const std::string &right_string = std::get<std::string>(right);
            return *left_string < right_string ? -1 : (*left_string > right_string ? 1 : 0);
        }

        throw std::invalid_argument("Cannot compare values of incompatible types");
    }
} // namespace entry
