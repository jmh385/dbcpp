#pragma once
#include <variant>
#include <string>

namespace entry
{
    using ValueType = std::variant<int, double, bool, std::string>;
} // namespace entry
