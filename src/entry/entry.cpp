#pragma once
#include <unordered_map>
#include <utility>
#include "variant.cpp"
namespace entry
{
    class Entry
    {
    private:
        std::unordered_map<std::string, ValueType> values;

    public:
        Entry(/* args */);
        Entry(std::unordered_map<std::string, ValueType> *values);
        Entry(std::unordered_map<std::string, ValueType> values);
        ~Entry();
        std::unordered_map<std::string, ValueType> *get_values();
        const std::unordered_map<std::string, ValueType> *get_values() const;
        void set_value(std::string, ValueType);
    };

    Entry::Entry(/* args */)
    {
    }

    Entry::Entry(std::unordered_map<std::string, ValueType> *values)
    {
        if (values != nullptr)
        {
            this->values = *values;
        }
    }

    Entry::Entry(std::unordered_map<std::string, ValueType> values) : values(std::move(values))
    {
    }

    Entry::~Entry()
    {
    }

    std::unordered_map<std::string, ValueType> *Entry::get_values()
    {
        return &this->values;
    }

    const std::unordered_map<std::string, ValueType> *Entry::get_values() const
    {
        return &this->values;
    }

    void Entry::set_value(std::string field_name, ValueType value)
    {
        this->values.insert_or_assign(field_name, std::move(value));
    }

} // namespace entry
