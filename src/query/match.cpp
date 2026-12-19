#pragma once
#include <string>
#include <utility>
#include "../entry/entry.cpp"
#include "../entry/compare.cpp"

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

    enum class RangeOperator
    {
        Less,
        LessEqual,
        Greater,
        GreaterEqual
    };

    class RangeMatch : public Match
    {
    private:
        std::string field_name;
        entry::ValueType bound;
        RangeOperator range_operator;

    public:
        RangeMatch(std::string field_name, entry::ValueType bound, RangeOperator range_operator);
        ~RangeMatch();
        const std::string &get_field_name() const;
        const entry::ValueType &get_bound() const;
        RangeOperator get_operator() const;
        bool matches(const entry::Entry *entry) const override;
    };

    RangeMatch::RangeMatch(std::string field_name, entry::ValueType bound, RangeOperator range_operator)
        : field_name(std::move(field_name)), bound(std::move(bound)), range_operator(range_operator)
    {
    }

    RangeMatch::~RangeMatch()
    {
    }

    const std::string &RangeMatch::get_field_name() const
    {
        return this->field_name;
    }

    const entry::ValueType &RangeMatch::get_bound() const
    {
        return this->bound;
    }

    RangeOperator RangeMatch::get_operator() const
    {
        return this->range_operator;
    }

    bool RangeMatch::matches(const entry::Entry *entry) const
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

        const int comparison = entry::compare_values(it->second, this->bound);
        switch (this->range_operator)
        {
        case RangeOperator::Less:
            return comparison < 0;
        case RangeOperator::LessEqual:
            return comparison <= 0;
        case RangeOperator::Greater:
            return comparison > 0;
        case RangeOperator::GreaterEqual:
            return comparison >= 0;
        }
        return false;
    }

} // namespace query
