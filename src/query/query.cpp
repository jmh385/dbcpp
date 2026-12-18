#pragma once
#include <set>
#include <string>
#include "filter.cpp"

namespace query
{
    class Query
    {
    private:
        const Filter *filter;

    public:
        Query(/* args */);
        explicit Query(const Filter *filter);
        virtual ~Query();
        virtual const std::set<std::string> *get_fields() const = 0;
        virtual const Filter *get_filter() const;
        virtual bool matches(const entry::Entry *entry) const;
    };

    Query::Query(/* args */) : filter(nullptr)
    {
    }

    Query::Query(const Filter *filter) : filter(filter)
    {
    }

    Query::~Query()
    {
    }

    const Filter *Query::get_filter() const
    {
        return this->filter;
    }

    bool Query::matches(const entry::Entry *entry) const
    {
        if (entry == nullptr)
        {
            return false;
        }
        if (this->filter == nullptr)
        {
            return true;
        }
        return this->filter->matches(entry);
    }

} // namespace query
