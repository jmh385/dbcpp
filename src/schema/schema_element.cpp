#pragma once
#include <any>
#include <stdexcept>
#include <string>
#include <vector>
#include "field_type.cpp"
#include "type_constraint.cpp"
#include "../entry/variant.cpp"

using namespace std;
namespace schema
{
    class SchemaElement
    {
    private:
        string name;
        FieldType fieldType;
        TypeConstraint type_constraint;
        vector<const Constraint *> constraints;

    public:
        SchemaElement(string name, FieldType fieldType);
        ~SchemaElement();
        string get_name() const;
        FieldType get_field_type() const;
        bool supports_range() const;
        entry::ValueType coerce(const std::any &raw_value) const;
        void add_constraint(const Constraint *constraint);
        vector<const Constraint *> get_constraints() const;
        bool validate(const entry::ValueType &value) const;
    };
    
    SchemaElement::SchemaElement(string name, FieldType fieldType): name(name), fieldType(fieldType), type_constraint(fieldType) {}
    
    SchemaElement::~SchemaElement()
    {
    }

    string SchemaElement::get_name() const
    {
        return this->name;
    }

    FieldType SchemaElement::get_field_type() const
    {
        return this->fieldType;
    }

    bool SchemaElement::supports_range() const
    {
        return schema::supports_range(this->fieldType);
    }

    void SchemaElement::add_constraint(const Constraint *constraint)
    {
        if (constraint == nullptr)
        {
            throw std::invalid_argument("Constraint must not be null");
        }
        this->constraints.push_back(constraint);
    }

    vector<const Constraint *> SchemaElement::get_constraints() const
    {
        vector<const Constraint *> result;
        result.reserve(1 + this->constraints.size());
        result.push_back(&this->type_constraint);
        result.insert(result.end(), this->constraints.begin(), this->constraints.end());
        return result;
    }

    bool SchemaElement::validate(const entry::ValueType &value) const
    {
        if (!this->type_constraint.validate(value))
        {
            return false;
        }

        for (const Constraint *constraint : this->constraints)
        {
            if (!constraint->validate(value))
            {
                return false;
            }
        }
        return true;
    }

    entry::ValueType SchemaElement::coerce(const std::any &raw_value) const
    {
        switch (this->fieldType)
        {
        case FieldType::Boolean:
        {
            const bool *value = std::any_cast<bool>(&raw_value);
            if (value != nullptr)
            {
                return *value;
            }
            break;
        }
        case FieldType::Int:
        {
            const int *value = std::any_cast<int>(&raw_value);
            if (value != nullptr)
            {
                return *value;
            }
            break;
        }
        case FieldType::Double:
        {
            const double *value = std::any_cast<double>(&raw_value);
            if (value != nullptr)
            {
                return *value;
            }
            const int *int_value = std::any_cast<int>(&raw_value);
            if (int_value != nullptr)
            {
                return static_cast<double>(*int_value);
            }
            break;
        }
        case FieldType::String:
        {
            const std::string *value = std::any_cast<std::string>(&raw_value);
            if (value != nullptr)
            {
                return *value;
            }
            break;
        }
        }

        throw std::runtime_error("Field '" + this->name + "' has a value with an incompatible type for the schema");
    }

} // namespace schema

