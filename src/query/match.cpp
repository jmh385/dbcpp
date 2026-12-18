#pragma once
#include <string>
#include <utility>
#include "../entry/entry.cpp"

namespace query
{
    class Match
    {
    public:
        Match(/* args */);
        virtual ~Match();
        virtual bool matches(const entry::Entry *entry) const = 0;
    };

    Match::Match(/* args */)
    {
    }

    Match::~Match()
    {
    }

    class FieldMatch : public Match
    {
    private:
        std::string field_name;
        entry::ValueType expected_value;

    public:
        FieldMatch(std::string field_name, entry::ValueType expected_value);
        ~FieldMatch();
        const std::string &get_field_name() const;
        const entry::ValueType &get_expected_value() const;
        bool matches(const entry::Entry *entry) const override;
    };

    FieldMatch::FieldMatch(std::string field_name, entry::ValueType expected_value)
        : field_name(std::move(field_name)), expected_value(std::move(expected_value))
    {
    }

    FieldMatch::~FieldMatch()
    {
    }

    const std::string &FieldMatch::get_field_name() const
    {
        return this->field_name;
    }

    const entry::ValueType &FieldMatch::get_expected_value() const
    {
        return this->expected_value;
    }

    bool FieldMatch::matches(const entry::Entry *entry) const
    {
        if (entry == nullptr)
        {
            return false;
        }

        const std::unordered_map<std::string, entry::ValueType> *values = entry->get_values();
        if (values == nullptr)
        {
            return false;
        }

        std::unordered_map<std::string, entry::ValueType>::const_iterator it = values->find(this->field_name);
        if (it == values->end())
        {
            return false;
        }

        return it->second == this->expected_value;
    }

} // namespace query
