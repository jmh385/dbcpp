#pragma once
#include "../entry/variant.cpp"

namespace schema
{
    class Constraint
    {
    public:
        Constraint(/* args */);
        virtual ~Constraint();
        virtual bool validate(const entry::ValueType &value) const = 0;
    };

    Constraint::Constraint(/* args */)
    {
    }

    Constraint::~Constraint()
    {
    }

} // namespace schema
