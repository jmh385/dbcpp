#pragma once
#include <string>
#include "index.cpp"

namespace index
{
    class SingleFieldIndex : public index::Index
    {
    private:
        std::string fieldName;

    public:
        SingleFieldIndex(std::string fieldName);
        ~SingleFieldIndex();
        bool can_index(query::Query *query) override
        {
            std::set<std::string> *fields = query->get_fields();
            return fields->find(fieldName) != fields->end();
        }
    };

    SingleFieldIndex::SingleFieldIndex(std::string fieldName) : fieldName(fieldName)
    {
    }

    SingleFieldIndex::~SingleFieldIndex()
    {
    }

} // namespace index
