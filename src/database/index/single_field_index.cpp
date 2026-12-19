#pragma once
#include <algorithm>
#include <any>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>
#include "index.cpp"

namespace index
{
    namespace
    {
        std::vector<std::string> read_keys(const std::unordered_map<std::string, std::any> &record)
        {
            std::unordered_map<std::string, std::any>::const_iterator it = record.find("keys");
            if (it == record.end())
            {
                return std::vector<std::string>();
            }
            const std::vector<std::string> *keys = std::any_cast<std::vector<std::string>>(&it->second);
            if (keys == nullptr)
            {
                return std::vector<std::string>();
            }
            return *keys;
        }

        void write_keys(storage::Storage *store, const std::string &path, const std::string &bucket, std::vector<std::string> keys)
        {
            if (keys.empty())
            {
                store->remove(path, bucket);
                return;
            }
            std::unordered_map<std::string, std::any> record;
            record.emplace("keys", std::any(std::move(keys)));
            store->load(path, bucket, std::move(record));
        }
    } // namespace

    class SingleFieldIndex : public index::Index
    {
    private:
        std::string fieldName;

    public:
        SingleFieldIndex(std::string fieldName);
        ~SingleFieldIndex() override;
        IndexKind get_kind() const override;
        bool can_index(const query::Query *query) const override;
        const std::string &get_field_name() const override;
        void add(storage::Storage *store, const std::string &path, const std::string &primary_key, const entry::ValueType &value) const override;
        void remove(storage::Storage *store, const std::string &path, const std::string &primary_key, const entry::ValueType &value) const override;
        std::vector<std::string> lookup(storage::Storage *store, const std::string &path, const entry::ValueType &value) const override;
    };

    SingleFieldIndex::SingleFieldIndex(std::string fieldName) : fieldName(std::move(fieldName))
    {
    }

    SingleFieldIndex::~SingleFieldIndex()
    {
    }

    IndexKind SingleFieldIndex::get_kind() const
    {
        return IndexKind::SingleField;
    }

    bool SingleFieldIndex::can_index(const query::Query *query) const
    {
        if (query == nullptr)
        {
            return false;
        }
        const std::set<std::string> *fields = query->get_fields();
        if (fields == nullptr)
        {
            return false;
        }
        return fields->find(this->fieldName) != fields->end();
    }

    const std::string &SingleFieldIndex::get_field_name() const
    {
        return this->fieldName;
    }

    void SingleFieldIndex::add(storage::Storage *store, const std::string &path, const std::string &primary_key, const entry::ValueType &value) const
    {
        if (store == nullptr)
        {
            throw std::invalid_argument("Storage must not be null");
        }

        std::string bucket = encode_value(value);
        std::vector<std::string> keys = read_keys(store->get(path, bucket));
        if (std::find(keys.begin(), keys.end(), primary_key) == keys.end())
        {
            keys.push_back(primary_key);
        }
        write_keys(store, path, std::move(bucket), std::move(keys));
    }

    void SingleFieldIndex::remove(storage::Storage *store, const std::string &path, const std::string &primary_key, const entry::ValueType &value) const
    {
        if (store == nullptr)
        {
            throw std::invalid_argument("Storage must not be null");
        }

        std::string bucket = encode_value(value);
        std::vector<std::string> keys = read_keys(store->get(path, bucket));
        keys.erase(std::remove(keys.begin(), keys.end(), primary_key), keys.end());
        write_keys(store, path, std::move(bucket), std::move(keys));
    }

    std::vector<std::string> SingleFieldIndex::lookup(storage::Storage *store, const std::string &path, const entry::ValueType &value) const
    {
        if (store == nullptr)
        {
            throw std::invalid_argument("Storage must not be null");
        }
        return read_keys(store->get(path, encode_value(value)));
    }

} // namespace index
