#pragma once
#include <string>
#include <variant>
#include "constraint.cpp"
#include "field_type.cpp"

namespace schema
{
    class TypeConstraint : public Constraint
    {
    private:
        FieldType fieldType;

    public:
        TypeConstraint(FieldType fieldType);
        ~TypeConstraint();
        FieldType get_field_type() const;
        bool validate(const entry::ValueType &value) const override;
    };

    TypeConstraint::TypeConstraint(FieldType fieldType) : fieldType(fieldType)
    {
    }

    TypeConstraint::~TypeConstraint()
    {
    }

    FieldType TypeConstraint::get_field_type() const
    {
        return this->fieldType;
    }

    bool TypeConstraint::validate(const entry::ValueType &value) const
    {
        switch (this->fieldType)
        {
        case FieldType::Boolean:
            return std::holds_alternative<bool>(value);
        case FieldType::Int:
            return std::holds_alternative<int>(value);
        case FieldType::Double:
            return std::holds_alternative<double>(value);
        case FieldType::String:
            return std::holds_alternative<std::string>(value);
        }
        return false;
    }

} // namespace schema
