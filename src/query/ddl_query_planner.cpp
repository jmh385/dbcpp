#pragma once
#include <any>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "storage/storage.cpp"
#include "database/collection/collection.cpp"

namespace query
{
    class DdlQueryPlanner
    {
    private:
        storage::Storage *store;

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

    void DdlQueryPlanner::create(std::string database_name, const database::Collection &collection)
    {
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> collections = this->store->get_path(database_name);
        if (collections.find(collection.get_id()) != collections.end())
        {
            throw std::runtime_error("Collection '" + collection.get_id() + "' already exists");
        }
        this->store->load(std::move(database_name), collection.get_id(), collection.to_map());
    }

    database::Collection *DdlQueryPlanner::find_by_id(std::string database_name, std::string id)
    {
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> collections = this->store->get_path(database_name);
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>>::const_iterator it = collections.find(id);
        if (it == collections.end())
        {
            return nullptr;
        }
        return database::Collection::from_map(std::move(id), it->second);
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
                result.push_back(database::Collection::from_map(collection.first, collection.second));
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
        this->store->load(std::move(database_name), collection.get_id(), collection.to_map());
    }

    bool DdlQueryPlanner::remove(std::string database_name, std::string id)
    {
        return this->store->remove(std::move(database_name), std::move(id));
    }

} // namespace query
