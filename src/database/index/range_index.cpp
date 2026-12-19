#pragma once
#include <algorithm>
#include <any>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "index.cpp"
#include "../../entry/compare.cpp"

namespace index
{
    namespace
    {
        const char *const range_bucket = "__range__";

        std::vector<std::string> read_strings(const std::unordered_map<std::string, std::any> &record, const std::string &field)
        {
            std::unordered_map<std::string, std::any>::const_iterator it = record.find(field);
            if (it == record.end())
            {
                return std::vector<std::string>();
            }
            const std::vector<std::string> *values = std::any_cast<std::vector<std::string>>(&it->second);
            if (values == nullptr)
            {
                return std::vector<std::string>();
            }
            return *values;
        }

        void write_range_entries(storage::Storage *store, const std::string &path, std::vector<std::string> values, std::vector<std::string> keys)
        {
            if (values.empty() || keys.empty())
            {
                store->remove(path, range_bucket);
                return;
            }
            std::unordered_map<std::string, std::any> record;
            record.emplace("values", std::any(std::move(values)));
            record.emplace("keys", std::any(std::move(keys)));
            store->load(path, range_bucket, std::move(record));
        }

        int compare_encoded(const std::string &encoded, const entry::ValueType &value)
        {
            return entry::compare_values(decode_value(encoded), value);
        }
    } // namespace

    class RangeIndex : public index::Index
    {
    private:
        std::string fieldName;

    public:
        RangeIndex(std::string fieldName);
        ~RangeIndex() override;
        IndexKind get_kind() const override;
        bool supports_range() const override;
        bool can_index(const query::Query *query) const override;
        const std::string &get_field_name() const override;
        void add(storage::Storage *store, const std::string &path, const std::string &primary_key, const entry::ValueType &value) const override;
        void remove(storage::Storage *store, const std::string &path, const std::string &primary_key, const entry::ValueType &value) const override;
        std::vector<std::string> lookup(storage::Storage *store, const std::string &path, const entry::ValueType &value) const override;
        std::vector<std::string> range_lookup(storage::Storage *store, const std::string &path, const entry::ValueType *lower, bool lower_inclusive, const entry::ValueType *upper, bool upper_inclusive) const override;
    };

    RangeIndex::RangeIndex(std::string fieldName) : fieldName(std::move(fieldName))
    {
    }

    RangeIndex::~RangeIndex()
    {
    }

    IndexKind RangeIndex::get_kind() const
    {
        return IndexKind::Range;
    }

    bool RangeIndex::supports_range() const
    {
        return true;
    }

    bool RangeIndex::can_index(const query::Query *query) const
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

    const std::string &RangeIndex::get_field_name() const
    {
        return this->fieldName;
    }

    void RangeIndex::add(storage::Storage *store, const std::string &path, const std::string &primary_key, const entry::ValueType &value) const
    {
        if (store == nullptr)
        {
            throw std::invalid_argument("Storage must not be null");
        }

        std::unordered_map<std::string, std::any> record = store->get(path, range_bucket);
        std::vector<std::string> values = read_strings(record, "values");
        std::vector<std::string> keys = read_strings(record, "keys");
        if (values.size() != keys.size())
        {
            values.clear();
            keys.clear();
        }

        std::string encoded = encode_value(value);
        std::vector<std::string>::size_type position = values.size();
        for (std::vector<std::string>::size_type i = 0; i < values.size(); ++i)
        {
            if (compare_encoded(values[i], value) > 0)
            {
                position = i;
                break;
            }
        }
        values.insert(values.begin() + static_cast<std::ptrdiff_t>(position), encoded);
        keys.insert(keys.begin() + static_cast<std::ptrdiff_t>(position), primary_key);
        write_range_entries(store, path, std::move(values), std::move(keys));
    }

    void RangeIndex::remove(storage::Storage *store, const std::string &path, const std::string &primary_key, const entry::ValueType &value) const
    {
        if (store == nullptr)
        {
            throw std::invalid_argument("Storage must not be null");
        }

        std::unordered_map<std::string, std::any> record = store->get(path, range_bucket);
        std::vector<std::string> values = read_strings(record, "values");
        std::vector<std::string> keys = read_strings(record, "keys");
        if (values.size() != keys.size())
        {
            values.clear();
            keys.clear();
        }

        std::string encoded = encode_value(value);
        for (std::vector<std::string>::size_type i = 0; i < values.size(); ++i)
        {
            if (values[i] == encoded && keys[i] == primary_key)
            {
                values.erase(values.begin() + static_cast<std::ptrdiff_t>(i));
                keys.erase(keys.begin() + static_cast<std::ptrdiff_t>(i));
                break;
            }
        }
        write_range_entries(store, path, std::move(values), std::move(keys));
    }

    std::vector<std::string> RangeIndex::lookup(storage::Storage *store, const std::string &path, const entry::ValueType &value) const
    {
        return this->range_lookup(store, path, &value, true, &value, true);
    }

    std::vector<std::string> RangeIndex::range_lookup(storage::Storage *store, const std::string &path, const entry::ValueType *lower, bool lower_inclusive, const entry::ValueType *upper, bool upper_inclusive) const
    {
        if (store == nullptr)
        {
            throw std::invalid_argument("Storage must not be null");
        }

        std::unordered_map<std::string, std::any> record = store->get(path, range_bucket);
        std::vector<std::string> values = read_strings(record, "values");
        std::vector<std::string> keys = read_strings(record, "keys");
        if (values.size() != keys.size())
        {
            return std::vector<std::string>();
        }

        std::vector<std::string>::size_type start = 0;
        if (lower != nullptr)
        {
            while (start < values.size())
            {
                int comparison = compare_encoded(values[start], *lower);
                if (comparison > 0 || (comparison == 0 && lower_inclusive))
                {
                    break;
                }
                ++start;
            }
        }

        std::vector<std::string>::size_type end = start;
        if (upper != nullptr)
        {
            while (end < values.size())
            {
                int comparison = compare_encoded(values[end], *upper);
                if (comparison > 0 || (comparison == 0 && !upper_inclusive))
                {
                    break;
                }
                ++end;
            }
        }
        else
        {
            end = values.size();
        }

        return std::vector<std::string>(keys.begin() + static_cast<std::ptrdiff_t>(start), keys.begin() + static_cast<std::ptrdiff_t>(end));
    }

} // namespace index
