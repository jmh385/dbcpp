#pragma once
#include <any>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "../storage/storage.cpp"
#include "../entry/entry.cpp"
#include "../schema/schema.cpp"
#include "ddl_query_planner.cpp"
#include "query.cpp"

namespace query
{
    class DmlQueryPlanner
    {
    private:
        storage::Storage *store;
        DdlQueryPlanner *ddl;
        std::string database_name;

        std::unique_ptr<database::Collection> require_collection(const std::string &table);
        void add_index_entries(database::Collection *collection, const std::string &table, const std::string &key, const entry::Entry &entry);
        void remove_index_entries(database::Collection *collection, const std::string &table, const std::string &key);

    public:
        DmlQueryPlanner(storage::Storage *store, DdlQueryPlanner *ddl, std::string database_name);
        ~DmlQueryPlanner();
        entry::Entry *find(std::string table, std::string key);
        void *create(std::string table, std::string key, entry::Entry entry);
        void *update(std::string table, std::string key, entry::Entry entry);
        bool remove(std::string table, std::string key);
        std::vector<entry::Entry *> query(std::string table, const query::Query *query);
    };

    namespace
    {
        std::vector<const FieldMatch *> collect_field_matches(const Filter *filter)
        {
            std::vector<const FieldMatch *> result;
            if (filter == nullptr)
            {
                return result;
            }

            const AndFilter *and_filter = dynamic_cast<const AndFilter *>(filter);
            if (and_filter != nullptr)
            {
                for (const Match *match : and_filter->get_matches())
                {
                    const FieldMatch *field_match = dynamic_cast<const FieldMatch *>(match);
                    if (field_match != nullptr)
                    {
                        result.push_back(field_match);
                    }
                }
                return result;
            }

            const FieldMatch *field_match = dynamic_cast<const FieldMatch *>(filter);
            if (field_match != nullptr)
            {
                result.push_back(field_match);
            }
            return result;
        }

        std::vector<const RangeMatch *> collect_range_matches(const Filter *filter)
        {
            std::vector<const RangeMatch *> result;
            if (filter == nullptr)
            {
                return result;
            }

            const AndFilter *and_filter = dynamic_cast<const AndFilter *>(filter);
            if (and_filter != nullptr)
            {
                for (const Match *match : and_filter->get_matches())
                {
                    const RangeMatch *range_match = dynamic_cast<const RangeMatch *>(match);
                    if (range_match != nullptr)
                    {
                        result.push_back(range_match);
                    }
                }
                return result;
            }

            const RangeMatch *range_match = dynamic_cast<const RangeMatch *>(filter);
            if (range_match != nullptr)
            {
                result.push_back(range_match);
            }
            return result;
        }

        std::vector<std::string> range_keys(const index::Index *idx, storage::Storage *store, const std::string &path, const RangeMatch *match)
        {
            const entry::ValueType *bound = &match->get_bound();
            switch (match->get_operator())
            {
            case RangeOperator::Less:
                return idx->range_lookup(store, path, nullptr, false, bound, false);
            case RangeOperator::LessEqual:
                return idx->range_lookup(store, path, nullptr, false, bound, true);
            case RangeOperator::Greater:
                return idx->range_lookup(store, path, bound, false, nullptr, false);
            case RangeOperator::GreaterEqual:
                return idx->range_lookup(store, path, bound, true, nullptr, false);
            }
            return std::vector<std::string>();
        }
    } // namespace

    DmlQueryPlanner::DmlQueryPlanner(storage::Storage *store, DdlQueryPlanner *ddl, std::string database_name)
        : store(store), ddl(ddl), database_name(std::move(database_name))
    {
        if (this->store == nullptr)
        {
            throw std::invalid_argument("Storage must not be null");
        }
        if (this->ddl == nullptr)
        {
            throw std::invalid_argument("DdlQueryPlanner must not be null");
        }
    }

    DmlQueryPlanner::~DmlQueryPlanner()
    {
    }

    std::unique_ptr<database::Collection> DmlQueryPlanner::require_collection(const std::string &table)
    {
        std::unique_ptr<database::Collection> collection(this->ddl->find_by_id(this->database_name, table));
        if (collection == nullptr)
        {
            throw std::runtime_error("Collection '" + table + "' does not exist in database '" + this->database_name + "'");
        }
        return collection;
    }

    void DmlQueryPlanner::add_index_entries(database::Collection *collection, const std::string &table, const std::string &key, const entry::Entry &entry)
    {
        const std::unordered_map<std::string, entry::ValueType> *values = entry.get_values();
        if (values == nullptr)
        {
            return;
        }
        for (const index::Index *idx : collection->get_indexes())
        {
            const std::string &field = idx->get_field_name();
            std::unordered_map<std::string, entry::ValueType>::const_iterator it = values->find(field);
            if (it == values->end())
            {
                continue;
            }
            idx->add(this->store, index::data_path(this->database_name, table, field), key, it->second);
        }
    }

    void DmlQueryPlanner::remove_index_entries(database::Collection *collection, const std::string &table, const std::string &key)
    {
        std::unordered_map<std::string, std::any> raw = this->store->get(table, key);
        if (raw.empty())
        {
            return;
        }
        std::unique_ptr<entry::Entry> old_entry(collection->get_schema()->map_to_entry(raw));
        const std::unordered_map<std::string, entry::ValueType> *values = old_entry->get_values();
        for (const index::Index *idx : collection->get_indexes())
        {
            const std::string &field = idx->get_field_name();
            std::unordered_map<std::string, entry::ValueType>::const_iterator it = values->find(field);
            if (it == values->end())
            {
                continue;
            }
            idx->remove(this->store, index::data_path(this->database_name, table, field), key, it->second);
        }
    }

    entry::Entry *DmlQueryPlanner::find(std::string table, std::string key)
    {
        std::unique_ptr<database::Collection> collection = this->require_collection(table);
        std::unordered_map<std::string, std::any> raw_map = this->store->get(table, key);
        return collection->get_schema()->map_to_entry(raw_map);
    }

    void *DmlQueryPlanner::create(std::string table, std::string key, entry::Entry entry)
    {
        std::unique_ptr<database::Collection> collection = this->require_collection(table);
        schema::Schema *schema = collection->get_schema();
        if (!schema->validate(&entry))
        {
            throw std::runtime_error("Invalid Entry");
        }
        this->remove_index_entries(collection.get(), table, key);
        this->store->load(table, key, schema->entry_to_map(entry));
        this->add_index_entries(collection.get(), table, key, entry);
        return nullptr;
    }

    void *DmlQueryPlanner::update(std::string table, std::string key, entry::Entry entry)
    {
        std::unique_ptr<database::Collection> collection = this->require_collection(table);
        schema::Schema *schema = collection->get_schema();
        if (!schema->validate(&entry))
        {
            throw std::runtime_error("Invalid Entry");
        }
        this->remove_index_entries(collection.get(), table, key);
        this->store->load(table, key, schema->entry_to_map(entry));
        this->add_index_entries(collection.get(), table, key, entry);
        return nullptr;
    }

    bool DmlQueryPlanner::remove(std::string table, std::string key)
    {
        std::unique_ptr<database::Collection> collection = this->require_collection(table);
        this->remove_index_entries(collection.get(), table, key);
        return this->store->remove(std::move(table), std::move(key));
    }

    std::vector<entry::Entry *> DmlQueryPlanner::query(std::string table, const query::Query *query_object)
    {
        if (query_object == nullptr)
        {
            throw std::invalid_argument("Query must not be null");
        }

        std::unique_ptr<database::Collection> collection = this->require_collection(table);
        schema::Schema *schema = collection->get_schema();

        const index::Index *usable_index = nullptr;
        const FieldMatch *usable_match = nullptr;
        const RangeMatch *usable_range_match = nullptr;
        std::vector<const FieldMatch *> field_matches = collect_field_matches(query_object->get_filter());
        std::vector<const RangeMatch *> range_matches = collect_range_matches(query_object->get_filter());
        for (const index::Index *idx : collection->get_indexes())
        {
            if (!idx->can_index(query_object))
            {
                continue;
            }
            for (const FieldMatch *field_match : field_matches)
            {
                if (field_match->get_field_name() == idx->get_field_name())
                {
                    usable_index = idx;
                    usable_match = field_match;
                    break;
                }
            }
            if (usable_index == nullptr && idx->supports_range())
            {
                for (const RangeMatch *range_match : range_matches)
                {
                    if (range_match->get_field_name() == idx->get_field_name())
                    {
                        usable_index = idx;
                        usable_range_match = range_match;
                        break;
                    }
                }
            }
            if (usable_index != nullptr)
            {
                break;
            }
        }

        std::vector<entry::Entry *> results;
        try
        {
            if (usable_index != nullptr)
            {
                const std::string path = index::data_path(this->database_name, table, usable_index->get_field_name());
                std::vector<std::string> keys;
                if (usable_range_match != nullptr)
                {
                    keys = range_keys(usable_index, this->store, path, usable_range_match);
                }
                else
                {
                    keys = usable_index->lookup(this->store, path, usable_match->get_expected_value());
                }
                for (const std::string &key : keys)
                {
                    std::unordered_map<std::string, std::any> raw = this->store->get(table, key);
                    if (raw.empty())
                    {
                        continue;
                    }
                    std::unique_ptr<entry::Entry> current_entry(schema->map_to_entry(raw));
                    if (query_object->matches(current_entry.get()))
                    {
                        results.push_back(current_entry.release());
                    }
                }
                return results;
            }

            std::unordered_map<std::string, std::unordered_map<std::string, std::any>> buckets = this->store->get_path(table);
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
