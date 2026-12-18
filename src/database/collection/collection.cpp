#pragma once
#include <any>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "schema/schema.cpp"

namespace database
{
    class Collection
    {
    private:
        std::string name;
        std::vector<std::unique_ptr<schema::SchemaElement>> elements;
        schema::Schema schema;

        Collection(std::string name, const std::unordered_map<std::string, std::any> &raw_schema);

    public:
        Collection(std::string name, const schema::Schema *source_schema);
        ~Collection();
        const std::string &get_name() const;
        const std::string &get_id() const;
        schema::Schema *get_schema();
        const schema::Schema *get_schema() const;
        std::unordered_map<std::string, std::any> to_map() const;
        static Collection *from_map(std::string name, const std::unordered_map<std::string, std::any> &raw_schema);
    };

    Collection::Collection(std::string name, const schema::Schema *source_schema) : name(std::move(name))
    {
        if (source_schema == nullptr)
        {
            throw std::invalid_argument("Schema must not be null");
        }

        for (schema::SchemaElement *element : source_schema->get_schema_elements())
        {
            if (element == nullptr)
            {
                throw std::invalid_argument("Schema element must not be null");
            }

            std::unique_ptr<schema::SchemaElement> copy(new schema::SchemaElement(element->get_name(), element->get_field_type()));
            this->schema.add_element(copy.get());
            this->elements.push_back(std::move(copy));
        }
    }

    Collection::Collection(std::string name, const std::unordered_map<std::string, std::any> &raw_schema) : name(std::move(name))
    {
        for (const std::pair<const std::string, std::any> &field : raw_schema)
        {
            int field_type_value;
            try
            {
                field_type_value = std::any_cast<int>(field.second);
            }
            catch (const std::bad_any_cast &)
            {
                throw std::runtime_error("Field '" + field.first + "' has an invalid schema definition");
            }

            if (field_type_value < static_cast<int>(schema::FieldType::String) ||
                field_type_value > static_cast<int>(schema::FieldType::Double))
            {
                throw std::runtime_error("Field '" + field.first + "' has an invalid field type");
            }

            std::unique_ptr<schema::SchemaElement> element(new schema::SchemaElement(field.first, static_cast<schema::FieldType>(field_type_value)));
            this->schema.add_element(element.get());
            this->elements.push_back(std::move(element));
        }
    }

    Collection::~Collection()
    {
    }

    const std::string &Collection::get_name() const
    {
        return this->name;
    }

    const std::string &Collection::get_id() const
    {
        return this->name;
    }

    schema::Schema *Collection::get_schema()
    {
        return &this->schema;
    }

    const schema::Schema *Collection::get_schema() const
    {
        return &this->schema;
    }

    std::unordered_map<std::string, std::any> Collection::to_map() const
    {
        std::unordered_map<std::string, std::any> raw_schema;
        raw_schema.reserve(this->elements.size());
        for (const std::unique_ptr<schema::SchemaElement> &element : this->elements)
        {
            raw_schema.emplace(element->get_name(), std::any(static_cast<int>(element->get_field_type())));
        }
        return raw_schema;
    }

    Collection *Collection::from_map(std::string name, const std::unordered_map<std::string, std::any> &raw_schema)
    {
        return new Collection(std::move(name), raw_schema);
    }

} // namespace database
