#pragma once
#include "query/query.cpp"
namespace index
{
    class Index
    {
    private:
    public:
        Index(/* args */);
        ~Index();
        virtual bool can_index(query::Query *query) = 0;
    };

    Index::Index(/* args */)
    {
    }

    Index::~Index()
    {
    }

} // namespace index
