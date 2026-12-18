# Storage abstraction notes

Two implementations exist:

- `storage::InMemStorage` — default, process-lifetime only.
- `storage::CsvStorage` — persistent CSV files, selected with `skidbc csv <directory>` (default directory `data`).

## CSV layout

One CSV file per storage path, written under the storage root with each path segment escaped (`%XX` for characters outside `A-Za-z0-9._-`). File suffix `.csv`.

Columns: `path,bucket,field,type,value`, every field quoted, internal quotes doubled.

`type` is one of `int`, `double`, `bool`, `string`, `strings`. `strings` encodes `std::vector<std::string>` as `<count>;<escaped items>`; inside that list `\` and `,` are backslash-escaped. This covers row records, index definitions, and index key lists.

Limitations: each mutation rewrites the whole path file (no append log, no fsync, no atomic rename), no locking, and the whole store is loaded into memory at construction. Fine for the demo, not for concurrent or crash-sensitive use.

Indexes currently use `storage::Storage` as-is:

- Index definitions: path `__index_defs__/<database>/<collection>`, one bucket per indexed field.
- Index entries: path `__index_data__/<database>/<collection>/<field>`, bucket = encoded field value (`s:`, `i:`, `d:`, `b:` prefix), record = `{"keys": std::vector<std::string>}` of primary keys.

This works for now but the current abstraction forces some awkward behavior. Recommended changes, not made yet:

1. Atomic update / read-modify-write.
   `get` returns a copy of the record, `load` overwrites it. Every index entry add/remove is a get-modify-load cycle with no locking. Concurrent writers can lose keys. Add an atomic `update(path, bucket, fn)` or a transaction/unit-of-work that groups row + index updates so a crash cannot leave them out of sync.

2. Value-typed records instead of `std::any`.
   Records are `unordered_map<string, any>` and index buckets store a `vector<string>` inside `any`. This hides schema, needs runtime casts, and copies values on every `get`. Recommend typed APIs: `get_record`, `put_record`, and an index entry type holding key list. A storage-backed secondary index API (`IndexStorage` with add/remove/lookup) would also remove the path/bucket string conventions above from index code.

3. Key operations.
   Missing: erase whole path, list/scan buckets by prefix, range scan by ordered key, multi-get. Index lookup by exact value only needs `get`, but ordered indexes, uniqueness checks, and index rebuilds need scans/ranges. Currently dropping an index walks every bucket via repeated `remove`.

4. Path namespace and escaping.
   Paths are flat strings joined with `/`; database, collection, and field names containing `/` collide with the layout. Recommend explicit hierarchy objects or escaping. Also rows are stored at path `table` while collections and indexes are stored under `<database>/...`; unify this so table/collection names cannot collide across databases.

5. Lifecycle / cleanup.
   Index maintenance is duplicated in DML create, update, remove. If any of those fail halfway, row and index diverge. Recommend storage-level hooks or cascading delete of `__index_*` metadata on collection removal, driven by DDL, not by every DML path.

6. Query pushdown contract.
   Today DML reads all rows via `get_path` and filters in memory. For indexes to scale, storage should expose point lookup by primary key (already via `get(table, key)`), existence check, and ordered iteration for secondary indexes. A cursor/iterator would avoid copying whole paths into memory.
