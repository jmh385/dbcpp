#include <stdio.h>
#include "schema/field_type.cpp"
#include "schema/schema.cpp"
#include "schema/in_mem_schema_repository.cpp"
#include "schema/schema_element.cpp"

using namespace std;


int main() {
    
    schema::SchemaElement* elem = new schema::SchemaElement("key", schema::FieldType::String);
    schema::SchemaElement* elem1 = new schema::SchemaElement("key1", schema::FieldType::String);
    schema::SchemaElement* elem2 = new schema::SchemaElement("key2", schema::FieldType::String);
    schema::SchemaElement* elem3 = new schema::SchemaElement("key3", schema::FieldType::String);


    schema::Schema* sch = new schema::Schema();
    sch->add_element(elem);
    sch->add_element(elem1);
    sch->add_element(elem2);
    sch->add_element(elem3);

    schema::InMemSchmeaRepository* repo = new schema::InMemSchmeaRepository();
    repo -> createSchema(sch);

    return 0;
}