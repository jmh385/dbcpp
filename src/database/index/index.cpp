#pragma once
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>
#include "../../entry/variant.cpp"
#include "../../storage/storage.cpp"
#include "../../query/query.cpp"

namespace index
{
    enum class IndexKind
    {
        SingleField,
        Range
    };

    inline std::string kind_name(IndexKind kind)
    {
        switch (kind)
        {
        case IndexKind::Range:
            return "range";
        case IndexKind::SingleField:
            return "single";
        }
        return "single";
    }

    inline IndexKind parse_kind(const std::string &name)
    {
        if (name == "range")
        {
            return IndexKind::Range;
        }
        return IndexKind::SingleField;
    }

    inline std::string defs_path(const std::string &database_name, const std::string &collection_id)
    {
        return "__index_defs__/" + database_name + "/" + collection_id;
    }

    inline std::string data_path(const std::string &database_name, const std::string &collection_id, const std::string &field_name)
    {
        return "__index_data__/" + database_name + "/" + collection_id + "/" + field_name;
    }

    inline std::string encode_value(const entry::ValueType &value)
    {
        return std::visit([](const auto &v) -> std::string
                          {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, std::string>)
            {
                return "s:" + v;
            }
            else if constexpr (std::is_same_v<T, bool>)
            {
                return v ? "b:1" : "b:0";
            }
            else if constexpr (std::is_same_v<T, double>)
            {
                std::ostringstream out;
                out << "d:" << std::setprecision(17) << v;
                return out.str();
            }
            else
            {
                return "i:" + std::to_string(v);
            } }, value);
    }

    inline entry::ValueType decode_value(const std::string &encoded)
    {
        if (encoded.size() < 2 || encoded[1] != ':')
        {
            throw std::runtime_error("Invalid encoded index value '" + encoded + "'");
        }
        const std::string payload = encoded.substr(2);
        switch (encoded[0])
        {
        case 's':
            return payload;
        case 'b':
            if (payload == "1")
            {
                return true;
            }
            if (payload == "0")
            {
                return false;
            }
            break;
        case 'd':
            return std::stod(payload);
        case 'i':
            return std::stoi(payload);
        }
        throw std::runtime_error("Invalid encoded index value '" + encoded + "'");
    }

    class Index
    {
    private:
    public:
        Index(/* args */);
        virtual ~Index();
        virtual IndexKind get_kind() const = 0;
        virtual bool supports_range() const;
        virtual bool can_index(const query::Query *query) const = 0;
        virtual const std::string &get_field_name() const = 0;
        virtual void add(storage::Storage *store, const std::string &path, const std::string &primary_key, const entry::ValueType &value) const = 0;
        virtual void remove(storage::Storage *store, const std::string &path, const std::string &primary_key, const entry::ValueType &value) const = 0;
        virtual std::vector<std::string> lookup(storage::Storage *store, const std::string &path, const entry::ValueType &value) const = 0;
        virtual std::vector<std::string> range_lookup(storage::Storage *store, const std::string &path, const entry::ValueType *lower, bool lower_inclusive, const entry::ValueType *upper, bool upper_inclusive) const;
    };

    bool Index::supports_range() const
    {
        return false;
    }

    std::vector<std::string> Index::range_lookup(storage::Storage * /*store*/, const std::string & /*path*/, const entry::ValueType * /*lower*/, bool /*lower_inclusive*/, const entry::ValueType * /*upper*/, bool /*upper_inclusive*/) const
    {
        throw std::runtime_error("Index does not support range lookup");
    }

    Index::Index(/* args */)
    {
    }

    Index::~Index()
    {
    }

} // namespace index
