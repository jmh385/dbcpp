#pragma once
#include <any>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "../storage/storage.cpp"
#include "../database/collection/collection.cpp"

namespace query
{
    class DdlQueryPlanner
    {
    private:
        storage::Storage *store;

        void register_indexes(const std::string &database_name, const database::Collection &collection);
        void attach_indexes(const std::string &database_name, database::Collection *collection) const;
        void drop_indexes(const std::string &database_name, const std::string &collection_id);

    public:
        DdlQueryPlanner(storage::Storage *store);
        ~DdlQueryPlanner();
        void create(std::string database_name, const database::Collection &collection);
        database::Collection *find_by_id(std::string database_name, std::string id);
        std::vector<database::Collection *> get_collections(std::string database_name);
        void update(std::string database_name, const database::Collection &collection);
        bool remove(std::string database_name, std::string id);
    };

    DdlQueryPlanner::DdlQueryPlanner(storage::Storage *store) : store(store)
    {
    }

    DdlQueryPlanner::~DdlQueryPlanner()
    {
    }

    void DdlQueryPlanner::register_indexes(const std::string &database_name, const database::Collection &collection)
    {
        const std::string defs = index::defs_path(database_name, collection.get_id());
        for (const index::Index *idx : collection.get_indexes())
        {
            const std::string &field = idx->get_field_name();
            std::unordered_map<std::string, std::any> record;
            record.emplace("field", std::any(field));
            record.emplace("kind", std::any(index::kind_name(idx->get_kind())));
            this->store->load(defs, field, std::move(record));
        }
    }

    void DdlQueryPlanner::attach_indexes(const std::string &database_name, database::Collection *collection) const
    {
        if (collection == nullptr)
        {
            return;
        }
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> definitions = this->store->get_path(index::defs_path(database_name, collection->get_id()));
        for (const std::pair<const std::string, std::unordered_map<std::string, std::any>> &definition : definitions)
        {
            if (collection->get_schema()->get_element(definition.first) == nullptr)
            {
                continue;
            }
            std::string kind = "single";
            std::unordered_map<std::string, std::any>::const_iterator kind_it = definition.second.find("kind");
            if (kind_it != definition.second.end())
            {
                const std::string *stored_kind = std::any_cast<std::string>(&kind_it->second);
                if (stored_kind != nullptr)
                {
                    kind = *stored_kind;
                }
            }
            if (index::parse_kind(kind) == index::IndexKind::Range)
            {
                if (!collection->get_schema()->supports_range(definition.first))
                {
                    continue;
                }
                collection->add_range_index(definition.first);
            }
            else
            {
                collection->add_index(definition.first);
            }
        }
    }

    void DdlQueryPlanner::drop_indexes(const std::string &database_name, const std::string &collection_id)
    {
        const std::string defs = index::defs_path(database_name, collection_id);
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> definitions = this->store->get_path(defs);
        for (const std::pair<const std::string, std::unordered_map<std::string, std::any>> &definition : definitions)
        {
            const std::string path = index::data_path(database_name, collection_id, definition.first);
            std::unordered_map<std::string, std::unordered_map<std::string, std::any>> buckets = this->store->get_path(path);
            for (const std::pair<const std::string, std::unordered_map<std::string, std::any>> &bucket : buckets)
            {
                this->store->remove(path, bucket.first);
            }
            this->store->remove(defs, definition.first);
        }
    }

    void DdlQueryPlanner::create(std::string database_name, const database::Collection &collection)
    {
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> collections = this->store->get_path(database_name);
        if (collections.find(collection.get_id()) != collections.end())
        {
            throw std::runtime_error("Collection '" + collection.get_id() + "' already exists");
        }
        this->store->load(database_name, collection.get_id(), collection.to_map());
        this->register_indexes(database_name, collection);
    }

    database::Collection *DdlQueryPlanner::find_by_id(std::string database_name, std::string id)
    {
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> collections = this->store->get_path(database_name);
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>>::const_iterator it = collections.find(id);
        if (it == collections.end())
        {
            return nullptr;
        }
        std::unique_ptr<database::Collection> collection(database::Collection::from_map(id, it->second));
        this->attach_indexes(database_name, collection.get());
        return collection.release();
    }

    std::vector<database::Collection *> DdlQueryPlanner::get_collections(std::string database_name)
    {
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> collections = this->store->get_path(database_name);
        std::vector<database::Collection *> result;
        result.reserve(collections.size());
        try
        {
            for (const std::pair<const std::string, std::unordered_map<std::string, std::any>> &collection : collections)
            {
                std::unique_ptr<database::Collection> loaded(database::Collection::from_map(collection.first, collection.second));
                this->attach_indexes(database_name, loaded.get());
                result.push_back(loaded.release());
            }
        }
        catch (...)
        {
            for (database::Collection *collection : result)
            {
                delete collection;
            }
            throw;
        }
        return result;
    }

    void DdlQueryPlanner::update(std::string database_name, const database::Collection &collection)
    {
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> collections = this->store->get_path(database_name);
        if (collections.find(collection.get_id()) == collections.end())
        {
            throw std::runtime_error("Collection '" + collection.get_id() + "' does not exist");
        }
        this->store->load(database_name, collection.get_id(), collection.to_map());

        const std::string defs = index::defs_path(database_name, collection.get_id());
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> existing_defs = this->store->get_path(defs);

        std::unordered_map<std::string, index::IndexKind> declared;
        for (const index::Index *idx : collection.get_indexes())
        {
            declared.emplace(idx->get_field_name(), idx->get_kind());
        }

        for (const std::pair<const std::string, std::unordered_map<std::string, std::any>> &definition : existing_defs)
        {
            if (declared.find(definition.first) != declared.end())
            {
                continue;
            }
            const std::string path = index::data_path(database_name, collection.get_id(), definition.first);
            std::unordered_map<std::string, std::unordered_map<std::string, std::any>> buckets = this->store->get_path(path);
            for (const std::pair<const std::string, std::unordered_map<std::string, std::any>> &bucket : buckets)
            {
                this->store->remove(path, bucket.first);
            }
            this->store->remove(defs, definition.first);
        }

        for (const index::Index *idx : collection.get_indexes())
        {
            const std::string &field = idx->get_field_name();
            bool existed = existing_defs.find(field) != existing_defs.end();
            std::unordered_map<std::string, std::any> record;
            record.emplace("field", std::any(field));
            record.emplace("kind", std::any(index::kind_name(idx->get_kind())));
            this->store->load(defs, field, std::move(record));

            const std::string path = index::data_path(database_name, collection.get_id(), field);
            if (existed)
            {
                std::string existing_kind = "single";
                std::unordered_map<std::string, std::any>::const_iterator kind_it = existing_defs.find(field)->second.find("kind");
                if (kind_it != existing_defs.find(field)->second.end())
                {
                    const std::string *stored_kind = std::any_cast<std::string>(&kind_it->second);
                    if (stored_kind != nullptr)
                    {
                        existing_kind = *stored_kind;
                    }
                }
                if (index::parse_kind(existing_kind) == idx->get_kind())
                {
                    continue;
                }
                std::unordered_map<std::string, std::unordered_map<std::string, std::any>> buckets = this->store->get_path(path);
                for (const std::pair<const std::string, std::unordered_map<std::string, std::any>> &bucket : buckets)
                {
                    this->store->remove(path, bucket.first);
                }
            }

            std::unordered_map<std::string, std::unordered_map<std::string, std::any>> rows = this->store->get_path(collection.get_id());
            for (const std::pair<const std::string, std::unordered_map<std::string, std::any>> &row : rows)
            {
                std::unique_ptr<entry::Entry> parsed(collection.get_schema()->map_to_entry(row.second));
                const std::unordered_map<std::string, entry::ValueType> *values = parsed->get_values();
                std::unordered_map<std::string, entry::ValueType>::const_iterator it = values->find(field);
                if (it == values->end())
                {
                    continue;
                }
                idx->add(this->store, path, row.first, it->second);
            }
        }
    }

    bool DdlQueryPlanner::remove(std::string database_name, std::string id)
    {
        this->drop_indexes(database_name, id);
        return this->store->remove(std::move(database_name), std::move(id));
    }

} // namespace query
