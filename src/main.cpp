#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "query/ddl_query_planner.cpp"
#include "query/dml_query_planner.cpp"
#include "storage/csv_storage.cpp"
#include "storage/in_mem_storage.cpp"

using namespace std;

namespace
{
    // A Query needs a concrete subclass because Query::get_fields is pure virtual.
    class PersonQuery : public query::Query
    {
    private:
        std::set<std::string> fields;

    public:
        PersonQuery(const query::Filter *filter, std::set<std::string> fields)
            : query::Query(filter), fields(std::move(fields))
        {
        }

        const std::set<std::string> *get_fields() const override
        {
            return &this->fields;
        }
    };

    std::string format_value(const entry::ValueType &value)
    {
        return std::visit([](const auto &v) -> std::string
                          {
            if constexpr (std::is_same_v<std::decay_t<decltype(v)>, std::string>)
            {
                return v;
            }
            else
            {
                return std::to_string(v);
            } }, value);
    }

    entry::Entry make_person(const std::string &first_name, const std::string &last_name, int age)
    {
        entry::Entry person;
        person.set_value("first_name", std::string(first_name));
        person.set_value("last_name", std::string(last_name));
        person.set_value("age", age);
        return person;
    }

    void print_entry(const entry::Entry *person)
    {
        if (person == nullptr)
        {
            std::cout << "(not found)" << std::endl;
            return;
        }

        const std::unordered_map<std::string, entry::ValueType> *values = person->get_values();
        std::cout << "first_name=" << format_value(values->at("first_name"))
                  << " last_name=" << format_value(values->at("last_name"))
                  << " age=" << format_value(values->at("age")) << std::endl;
    }
} // namespace

int main(int argc, char **argv)
{
    // Usage: skidbc [inmem|csv [data-directory]]
    std::unique_ptr<storage::Storage> store;
    if (argc > 1 && std::string(argv[1]) == "csv")
    {
        std::string root = argc > 2 ? argv[2] : "data";
        store.reset(new storage::CsvStorage(root));
        std::cout << "Storage: csv (" << root << ")" << std::endl;
    }
    else
    {
        store.reset(new storage::InMemStorage());
        std::cout << "Storage: in-memory" << std::endl;
    }

    // --- Schema: Person(first_name: String, last_name: String, age: Int) ---
    schema::Schema person_schema;
    person_schema.add_element(new schema::SchemaElement("first_name", schema::FieldType::String));
    person_schema.add_element(new schema::SchemaElement("last_name", schema::FieldType::String));
    person_schema.add_element(new schema::SchemaElement("age", schema::FieldType::Int));

    database::Collection person_collection("person", &person_schema);
    person_collection.add_index("last_name");
    person_collection.add_range_index("age");
    database::Collection temp_collection("temp_person", &person_schema);

    // --- DDL operations ---
    query::DdlQueryPlanner ddl(store.get());

    auto ensure_collection = [&ddl](const database::Collection &collection)
    {
        std::unique_ptr<database::Collection> existing(ddl.find_by_id("app", collection.get_id()));
        if (existing == nullptr)
        {
            ddl.create("app", collection);
        }
        else
        {
            ddl.update("app", collection);
        }
    };

    // create
    ensure_collection(person_collection);
    ensure_collection(temp_collection);
    std::cout << "DDL create: person and temp_person created" << std::endl;

    // find_by_id
    database::Collection *found = ddl.find_by_id("app", "person");
    std::cout << "DDL find_by_id: " << (found != nullptr ? found->get_name() : "(not found)") << std::endl;
    delete found;

    // get_collections
    std::vector<database::Collection *> collections = ddl.get_collections("app");
    std::cout << "DDL get_collections:";
    for (database::Collection *collection : collections)
    {
        std::cout << " " << collection->get_name();
        delete collection;
    }
    std::cout << std::endl;

    // update
    database::Collection updated_person("person", &person_schema);
    updated_person.add_index("last_name");
    updated_person.add_range_index("age");
    ddl.update("app", updated_person);
    std::cout << "DDL update: person schema replaced" << std::endl;

    // remove
    std::cout << "DDL remove: temp_person " << (ddl.remove("app", "temp_person") ? "removed" : "not found") << std::endl;

    // --- DML operations ---
    query::DmlQueryPlanner dml(store.get(), &ddl, "app");

    // create
    dml.create("person", "p1", make_person("Alice", "Smith", 30));
    dml.create("person", "p2", make_person("Bob", "Smith", 30));
    dml.create("person", "p3", make_person("Carol", "Jones", 42));
    std::cout << "DML create: p1, p2, p3 inserted" << std::endl;

    // find
    entry::Entry *p1 = dml.find("person", "p1");
    std::cout << "DML find: ";
    print_entry(p1);
    delete p1;

    // update
    dml.update("person", "p1", make_person("Alice", "Smith", 31));
    entry::Entry *updated = dml.find("person", "p1");
    std::cout << "DML update: ";
    print_entry(updated);
    delete updated;

    // query: last_name == Smith AND age == 30
    query::FieldMatch lastName_match("last_name", std::string("Smith"));
    query::FieldMatch age_match("age", 30);
    query::AndFilter filter;
    filter.add_match(&lastName_match);
    filter.add_match(&age_match);
    PersonQuery smith30(&filter, {"last_name", "age"});

    std::vector<entry::Entry *> matches = dml.query("person", &smith30);
    std::cout << "DML query: " << matches.size() << " match(es)" << std::endl;
    for (entry::Entry *match : matches)
    {
        print_entry(match);
        delete match;
    }

    // query: age > 30 (range index)
    query::RangeMatch age_range("age", 30, query::RangeOperator::Greater);
    query::AndFilter range_filter;
    range_filter.add_match(&age_range);
    PersonQuery older_than_30(&range_filter, {"age"});

    std::vector<entry::Entry *> older = dml.query("person", &older_than_30);
    std::cout << "DML range query: " << older.size() << " match(es)" << std::endl;
    for (entry::Entry *match : older)
    {
        print_entry(match);
        delete match;
    }

    // remove
    std::cout << "DML remove: p3 " << (dml.remove("person", "p3") ? "removed" : "not found") << std::endl;

    return 0;
}
