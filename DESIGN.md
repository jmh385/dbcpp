# skidbc design

skidbc is a small document/relational hybrid store: collections hold schema-validated entries keyed by primary key, secondary indexes live in the storage layer, and query planners push predicates down to indexes when possible.

## Core model

```mermaid
classDiagram
    namespace entry {
        class ValueType {
            <<variant>>
            int
            double
            bool
            string
        }
        class Entry {
            -map values
            +get_values() map*
            +set_value(name, value)
        }
    }

    namespace schema {
        class FieldType {
            <<enumeration>>
            String
            Int
            Boolean
            Double
        }
        class Constraint {
            <<abstract>>
            +validate(value) bool
        }
        class TypeConstraint {
            -FieldType fieldType
            +validate(value) bool
        }
        class SchemaElement {
            -string name
            -FieldType fieldType
            -TypeConstraint type_constraint
            -constraints list
            +get_name() string
            +get_field_type() FieldType
            +supports_range() bool
            +coerce(raw) ValueType
            +validate(value) bool
        }
        class Schema {
            -elements SchemaElement*[]
            +add_element(element)
            +get_element(key) SchemaElement*
            +supports_range(key) bool
            +coerce_value(key, raw) ValueType
            +map_to_entry(raw_map) Entry*
            +entry_to_map(entry) map
            +validate(entry) bool
        }
    }

    namespace index {
        class Index {
            <<abstract>>
            +get_kind() IndexKind
            +supports_range() bool
            +can_index(query) bool
            +get_field_name() string
            +add(store, path, key, value)*
            +remove(store, path, key, value)*
            +lookup(store, path, value)* keys
            +range_lookup(store, path, lower, lower_inc, upper, upper_inc) keys
        }
        class IndexKind {
            <<enumeration>>
            SingleField
            Range
        }
        class SingleFieldIndex {
            -string fieldName
            +add(store, path, key, value)
            +remove(store, path, key, value)
            +lookup(store, path, value)
        }
        class RangeIndex {
            -string fieldName
            +add(store, path, key, value)
            +remove(store, path, key, value)
            +lookup(store, path, value)
            +range_lookup(store, path, lower, lower_inc, upper, upper_inc)
        }
    }

    namespace database {
        class Collection {
            -string name
            -elements SchemaElement list
            -Schema schema
            -indexes Index list
            +get_name() string
            +get_schema() Schema*
            +add_index(field)
            +add_range_index(field)
            +get_indexes() Index list
            +to_map() map
            +from_map(name, raw_schema)$ Collection*
        }
    }

    namespace storage {
        class Storage {
            <<abstract>>
            +load(path, bucket, data)
            +load_path(path, buckets)
            +get(path, bucket) map
            +get_path(path) map
            +remove(path, bucket) bool
        }
        class InMemStorage
        class CsvStorage {
            -filesystem::path root
            -PathMap paths
            -persist(path)
            -load_all()
        }
    }

    Entry *-- ValueType
    Schema "1" *-- "many" SchemaElement
    SchemaElement --> FieldType
    SchemaElement --> TypeConstraint
    SchemaElement o-- Constraint
    TypeConstraint --|> Constraint
    Constraint ..> ValueType : validates
    Schema ..> Entry : maps/validates
    Collection "1" *-- "many" SchemaElement
    Collection "1" *-- "1" Schema
    Collection "1" *-- "many" Index
    Index <|-- SingleFieldIndex
    Index <|-- RangeIndex
    Index --> IndexKind
    SingleFieldIndex ..> ValueType : encodes
    RangeIndex ..> ValueType : compares/encodes
    Storage <|-- InMemStorage
    Storage <|-- CsvStorage
    SingleFieldIndex ..> Storage : read/write
    RangeIndex ..> Storage : read/write
```

## Query layer

```mermaid
classDiagram
    namespace query {
        class Query {
            <<abstract>>
            -const Filter* filter
            +get_fields() fieldset*
            +get_filter() Filter*
            +matches(entry) bool
        }
        class Filter {
            <<abstract>>
            +matches(entry) bool
        }
        class AndFilter {
            -const Match*[] matchers
            +add_match(match)
            +get_matches() Match list
            +matches(entry) bool
        }
        class Match {
            <<abstract>>
            +matches(entry) bool
        }
        class FieldMatch {
            -string field_name
            -ValueType expected_value
            +get_field_name() string
            +get_expected_value() ValueType
            +matches(entry) bool
        }
        class RangeMatch {
            -string field_name
            -ValueType bound
            -RangeOperator range_operator
            +get_field_name() string
            +get_bound() ValueType
            +get_operator() RangeOperator
            +matches(entry) bool
        }
        class RangeOperator {
            <<enumeration>>
            Less
            LessEqual
            Greater
            GreaterEqual
        }
        class DdlQueryPlanner {
            -Storage* store
            +create(db, collection)
            +find_by_id(db, id) Collection*
            +get_collections(db) Collection list
            +update(db, collection)
            +remove(db, id) bool
        }
        class DmlQueryPlanner {
            -Storage* store
            -DdlQueryPlanner* ddl
            -string database_name
            +find(table, key) Entry*
            +create(table, key, entry)
            +update(table, key, entry)
            +remove(table, key) bool
            +query(table, query) Entry list
        }
    }

    Query *-- Filter
    Query ..> Entry : matches
    Filter <|-- AndFilter
    AndFilter o-- Match
    Match <|-- FieldMatch
    Match <|-- RangeMatch
    RangeMatch --> RangeOperator
    FieldMatch ..> Entry : equals check
    RangeMatch ..> Entry : ordered check
    Query ..> DdlQueryPlanner : DDL changes
    DmlQueryPlanner --> DdlQueryPlanner : loads collections
    DmlQueryPlanner --> Storage : row/index I/O
    DdlQueryPlanner --> Storage : metadata/index I/O
    DmlQueryPlanner --> Query : evaluates filter
    DdlQueryPlanner ..> Collection : serialize/deserialize
    DmlQueryPlanner ..> Index : add/remove/lookup
```

## Storage layout

```mermaid
flowchart LR
    subgraph CSV["CsvStorage / InMemStorage (path -> bucket -> record)"]
        C["&lt;database&gt;/&lt;collection&gt;<br/>bucket = collection id<br/>record = field -> FieldType int"]
        D["__index_defs__/&lt;db&gt;/&lt;collection&gt;<br/>bucket = field name<br/>record = field, kind"]
        S["__index_data__/&lt;db&gt;/&lt;collection&gt;/&lt;field&gt;<br/>single: bucket = s:/i:/d:/b: value<br/>range: bucket = __range__<br/>record = values[], keys[]"]
        R["&lt;table&gt;<br/>bucket = primary key<br/>record = field -> value"]
    end

    DDL["DdlQueryPlanner"] --> C
    DDL --> D
    DML["DmlQueryPlanner"] --> R
    IDX["Index implementation"] --> S
    DML --> IDX
```

## Index selection flow

```mermaid
flowchart TD
    A["DmlQueryPlanner::query(table, query)"] --> B["Load collection + schema"]
    B --> C{"Any index whose<br/>can_index(query)?"}
    C -- no --> F["Full scan of table path<br/>filter with query.matches"]
    C -- yes --> D{"Equality FieldMatch<br/>on same field?"}
    D -- yes --> E["index.lookup(store, data_path, expected)"]
    D -- no --> G{"RangeMatch on same field<br/>AND index.supports_range()?"}
    G -- yes --> H["index.range_lookup(store, path, lower, upper)"]
    G -- no --> C
    E --> I["Fetch rows by key from table path"]
    H --> I
    I --> J["Re-check query.matches on each row"]
    F --> K["Return entries"]
    J --> K
```

## Notes

- `Index` implementations are also used for DML maintenance (`add` on create/update, `remove` on update/delete).
- Range indexes only attach to `FieldType` values with `schema::supports_range` true (`Int`, `Double`, `String`); `Boolean` is rejected by `Collection::add_range_index`.
- Index definitions persist their `kind` (`single` or `range`), so reopened collections reconstruct the correct index class.
- Index data layout: single-field indexes are one bucket per encoded value; range indexes keep one sorted `values`/`keys` bucket and binary-search bounds.
- `DdlQueryPlanner::update` drops stale index data, rebuilds new indexes from existing rows, and rebuilds when an index kind changes.
