#pragma once
#include <stdexcept>
#include <utility>
#include <vector>
#include "match.cpp"

namespace query
{
    class Filter
    {
    public:
        Filter(/* args */);
        virtual ~Filter();
        virtual bool matches(const entry::Entry *entry) const = 0;
    };

    Filter::Filter(/* args */)
    {
    }

    Filter::~Filter()
    {
    }

    class AndFilter : public Filter
    {
    private:
        std::vector<const Match *> matchers;

    public:
        AndFilter(/* args */);
        explicit AndFilter(std::vector<const Match *> matchers);
        ~AndFilter();
        void add_match(const Match *match);
        const std::vector<const Match *> &get_matches() const;
        bool matches(const entry::Entry *entry) const override;
    };

    AndFilter::AndFilter(/* args */)
    {
    }

    AndFilter::AndFilter(std::vector<const Match *> matchers)
    {
        for (const Match *match : matchers)
        {
            this->add_match(match);
        }
    }

    AndFilter::~AndFilter()
    {
    }

    void AndFilter::add_match(const Match *match)
    {
        if (match == nullptr)
        {
            throw std::invalid_argument("Match must not be null");
        }
        this->matchers.push_back(match);
    }

    const std::vector<const Match *> &AndFilter::get_matches() const
    {
        return this->matchers;
    }

    bool AndFilter::matches(const entry::Entry *entry) const
    {
        if (entry == nullptr)
        {
            return false;
        }

        for (const Match *match : this->matchers)
        {
            if (!match->matches(entry))
            {
                return false;
            }
        }
        return true;
    }

} // namespace query
