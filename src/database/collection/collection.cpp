#pragma once
#include <any>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "../../schema/schema.cpp"
#include "../../database/index/single_field_index.cpp"
#include "../../database/index/range_index.cpp"

namespace database
{
    class Collection
    {
    private:
        std::string name;
        std::vector<std::unique_ptr<schema::SchemaElement>> elements;
        schema::Schema schema;
        std::vector<std::unique_ptr<index::Index>> indexes;

        Collection(std::string name, const std::unordered_map<std::string, std::any> &raw_schema);

    public:
        Collection(std::string name, const schema::Schema *source_schema);
        ~Collection();
        const std::string &get_name() const;
        const std::string &get_id() const;
        schema::Schema *get_schema();
        const schema::Schema *get_schema() const;
        void add_index(std::string field_name);
        void add_range_index(std::string field_name);
        std::vector<const index::Index *> get_indexes() const;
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

    void Collection::add_index(std::string field_name)
    {
        if (this->schema.get_element(field_name) == nullptr)
        {
            throw std::invalid_argument("Field '" + field_name + "' does not exist in the schema");
        }
        this->indexes.push_back(std::unique_ptr<index::Index>(new index::SingleFieldIndex(std::move(field_name))));
    }

    void Collection::add_range_index(std::string field_name)
    {
        schema::SchemaElement *element = this->schema.get_element(field_name);
        if (element == nullptr)
        {
            throw std::invalid_argument("Field '" + field_name + "' does not exist in the schema");
        }
        if (!element->supports_range())
        {
            throw std::invalid_argument("Field '" + field_name + "' has a type that does not support range indexing");
        }
        this->indexes.push_back(std::unique_ptr<index::Index>(new index::RangeIndex(std::move(field_name))));
    }

    std::vector<const index::Index *> Collection::get_indexes() const
    {
        std::vector<const index::Index *> result;
        result.reserve(this->indexes.size());
        for (const std::unique_ptr<index::Index> &idx : this->indexes)
        {
            result.push_back(idx.get());
        }
        return result;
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
