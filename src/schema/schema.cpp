#include <any>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>
#include "schema_element.cpp"
#include "../entry/entry.cpp"
#pragma once

using namespace std;

namespace schema
{
    class Schema
    {
    private:
        vector<SchemaElement *> vec;

    public:
        Schema();
        Schema(vector<SchemaElement *> vec);
        ~Schema();
        void add_element(SchemaElement *element);
        SchemaElement *get_element(std::string key) const;
        vector<SchemaElement *> get_schema_elements();
        vector<SchemaElement *> get_schema_elements() const;
        bool supports_range(std::string key) const;
        entry::ValueType coerce_value(std::string key, const std::any &raw_value) const;
        entry::Entry *map_to_entry(const std::unordered_map<std::string, std::any> &raw_map) const;
        std::unordered_map<std::string, std::any> entry_to_map(const entry::Entry &entry);
        bool validate(const entry::Entry &entry);
        bool validate(const entry::Entry *entry);
    };

    Schema::Schema()
    {
    }

    Schema::Schema(vector<SchemaElement *> vec)
    {
        this->vec = vec;
    }

    Schema::~Schema()
    {
    }

    void Schema::add_element(SchemaElement *element)
    {
        this->vec.push_back(element);
    }

    SchemaElement *Schema::get_element(std::string key) const
    {
        for (SchemaElement *element : this->vec)
        {
            if (element->get_name() == key)
            {
                return element;
            }
        }
        return nullptr;
    }

    vector<SchemaElement *> Schema::get_schema_elements()
    {
        return this->vec;
    }

    vector<SchemaElement *> Schema::get_schema_elements() const
    {
        return this->vec;
    }

    bool Schema::supports_range(std::string key) const
    {
        SchemaElement *element = this->get_element(key);
        if (element == nullptr)
        {
            return false;
        }
        return element->supports_range();
    }

    entry::ValueType Schema::coerce_value(std::string key, const std::any &raw_value) const
    {
        SchemaElement *element = this->get_element(key);
        if (element == nullptr)
        {
            throw std::runtime_error("Field '" + key + "' does not exist in the schema");
        }

        return element->coerce(raw_value);
    }

    entry::Entry *Schema::map_to_entry(const std::unordered_map<std::string, std::any> &raw_map) const
    {
        std::unordered_map<std::string, entry::ValueType> values;
        values.reserve(raw_map.size());
        for (const std::pair<const std::string, std::any> &variable : raw_map)
        {
            values.emplace(variable.first, this->coerce_value(variable.first, variable.second));
        }

        return new entry::Entry(std::move(values));
    }

    std::unordered_map<std::string, std::any> Schema::entry_to_map(const entry::Entry &entry)
    {
        std::unordered_map<std::string, std::any> raw_map;
        const std::unordered_map<std::string, entry::ValueType> *values = entry.get_values();
        if (values != nullptr)
        {
            raw_map.reserve(values->size());
            for (const std::pair<const std::string, entry::ValueType> &variable : *values)
            {
                std::any raw_value = std::visit([](const auto &value) -> std::any
                                                { return value; }, variable.second);
                raw_map.emplace(variable.first, std::move(raw_value));
            }
        }

        return raw_map;
    }

    bool Schema::validate(const entry::Entry &entry)
    {
        const std::unordered_map<std::string, entry::ValueType> *values = entry.get_values();
        if (values == nullptr)
        {
            return false;
        }

        for (SchemaElement *element : this->vec)
        {
            if (element == nullptr)
            {
                return false;
            }

            std::unordered_map<std::string, entry::ValueType>::const_iterator it = values->find(element->get_name());
            if (it == values->end())
            {
                return false;
            }

            if (!element->validate(it->second))
            {
                return false;
            }
        }
        return true;
    }

    bool Schema::validate(const entry::Entry *entry)
    {
        if (entry == nullptr)
        {
            return false;
        }
        return this->validate(*entry);
    }

} // namespace schema
