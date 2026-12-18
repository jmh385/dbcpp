
#pragma once
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include <any>
#include "storage/storage.cpp"
#include "entry/entry.cpp"
#include "schema/schema.cpp"
#include "query.cpp"

namespace query
{
    class DmlQueryPlanner
    {
    private:
        storage::Storage *store;

    public:
        DmlQueryPlanner(storage::Storage *store);
        ~DmlQueryPlanner();
        entry::Entry *find(std::string, std::string key, schema::Schema *schema);
        void *create(std::string, std::string key, entry::Entry entry, schema::Schema *schema);
        void *update(std::string table, std::string key, entry::Entry entry, schema::Schema *schema);
        bool remove(std::string table, std::string key);
        std::vector<entry::Entry *> query(std::string table, schema::Schema *schema, const query::Query *query);
    };

    DmlQueryPlanner::DmlQueryPlanner(storage::Storage *store) : store(store)
    {
    }

    DmlQueryPlanner::~DmlQueryPlanner()
    {
    }

    entry::Entry *DmlQueryPlanner::find(std::string table, std::string key, schema::Schema *schema)
    {
        if (schema == nullptr)
        {
            throw std::invalid_argument("Schema must not be null");
        }

        std::unordered_map<std::string, std::any> raw_map = this->store->get(table, key);
        return schema->map_to_entry(raw_map);
    }

    void *DmlQueryPlanner::create(std::string table, std::string key, entry::Entry entry, schema::Schema *schema)
    {
        if (schema == nullptr)
        {
            throw std::invalid_argument("Schema must not be null");
        }
        if (!schema->validate(&entry))
        {
            throw std::runtime_error("Invalid Entry");
        }
        this->store->load(std::move(table), std::move(key), schema->entry_to_map(entry));
        return nullptr;
    }

    void *DmlQueryPlanner::update(std::string table, std::string key, entry::Entry entry, schema::Schema *schema)
    {
        if (schema == nullptr)
        {
            throw std::invalid_argument("Schema must not be null");
        }
        if (!schema->validate(&entry))
        {
            throw std::runtime_error("Invalid Entry");
        }
        this->store->load(std::move(table), std::move(key), schema->entry_to_map(entry));
        return nullptr;
    }

    bool DmlQueryPlanner::remove(std::string table, std::string key)
    {
        return this->store->remove(std::move(table), std::move(key));
    }

    std::vector<entry::Entry *> DmlQueryPlanner::query(std::string table, schema::Schema *schema, const query::Query *query_object)
    {
        if (schema == nullptr)
        {
            throw std::invalid_argument("Schema must not be null");
        }
        if (query_object == nullptr)
        {
            throw std::invalid_argument("Query must not be null");
        }

        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> buckets = this->store->get_path(table);
        std::vector<entry::Entry *> results;
        try
        {
            for (const std::pair<const std::string, std::unordered_map<std::string, std::any>> &bucket : buckets)
            {
                std::unique_ptr<entry::Entry> current_entry(schema->map_to_entry(bucket.second));
                if (query_object->matches(current_entry.get()))
                {
                    results.push_back(current_entry.release());
                }
            }
        }
        catch (...)
        {
            for (entry::Entry *entry : results)
            {
                delete entry;
            }
            throw;
        }
        return results;
    }

} // namespace query
