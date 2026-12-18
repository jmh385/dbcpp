#include "../../schema/schema.cpp"
namespace database
{
    class Table
    {
    private:
        /* data */
    public:
        Table(/* args */);
        ~Table();
        virtual schema::Schema *get_schema() = 0;
        virtual std::string *get_name() = 0;
    };

    Table::Table(/* args */)
    {
    }

    Table::~Table()
    {
    }

} // namespace db
