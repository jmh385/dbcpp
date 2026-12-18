#pragma once
#include "../entry/entry.cpp"
#include "../schema/schema.cpp"
namespace database
{
    class Database
    {
    private:
        bool is_valid_entry(entry::Entry *entry, schema::Schema *sch);

    public:
        virtual bool add_entry(std::string table, entry::Entry *entry) = 0;
    };

    bool Database::is_valid_entry(entry::Entry *entry, schema::Schema *sch)
    {
        if (sch == nullptr)
        {
            return false;
        }
        return sch->validate(entry);
    }

} // namespace db
