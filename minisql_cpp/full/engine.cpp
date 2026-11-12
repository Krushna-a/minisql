// Transaction engine with ACID guarantees
#include "engine.h"
#include "lexer.h"
#include "parser.h"
#include <sstream>
#include <iomanip>

Engine::Engine(const std::string& data_dir) : in_transaction(false) {
    catalog = std::make_unique<Catalog>(data_dir);
    executor = std::make_unique<Executor>(this);
}

std::vector<Row> Engine::scan_table(const std::string& table) {
    if (!tables.count(table)) {
        return {};
    }
    return tables[table];
}

void Engine::check_primary_key(const std::string& table, const Row& row) {
    auto schema = catalog->get_table(table);
    
    if (schema.primary_key.empty()) return;
    
    auto pk_it = row.find(schema.primary_key);
    if (pk_it == row.end() || is_null(pk_it->second)) {
        throw SQLException("Primary key cannot be NULL");
    }
    
    // Check uniqueness
    if (!tables[table].empty()) {
        for (const auto& existing : tables[table]) {
            auto ex_it = existing.find(schema.primary_key);
            if (ex_it != existing.end() && 
                ExprEval::compare(pk_it->second, ex_it->second) == 0) {
                throw SQLException("Primary key violation: duplicate key value");
            }
        }
    }
}

void Engine::update_indexes(const std::string& table, Rowid rowid, const Row& row) {
    auto schema = catalog->get_table(table);
    
    for (const auto& idx_col : schema.indexes) {
        std::string idx_key = table + "." + idx_col;
        
        if (!indexes.count(idx_key)) {
            indexes[idx_key] = std::make_unique<BTree>();
        }
        
        auto it = row.find(idx_col);
        if (it != row.end()) {
            indexes[idx_key]->insert(it->second, rowid);
        }
    }
}

Row Engine::build_row(const TableSchema& schema, const std::vector<std::string>& columns,
                     const std::vector<Value>& values) {
    Row row;
    
    if (columns.empty()) {
        if (values.size() != schema.columns.size()) {
            throw SQLException("Value count doesn't match column count");
        }
        
        for (size_t i = 0; i < schema.columns.size(); i++) {
            row[schema.columns[i].name] = values[i];
        }
    } else {
        if (columns.size() != values.size()) {
            throw SQLException("Column and value count mismatch");
        }
        
        // Set defaults
        for (const auto& col : schema.columns) {
            row[col.name] = Value(std::monostate());
        }
        
        for (size_t i = 0; i < columns.size(); i++) {
            row[columns[i]] = values[i];
        }
    }
    
    return row;
}

std::vector<Row> Engine::execute_sql(const std::string& sql) {
    Lexer lexer(sql);
    auto tokens = lexer.tokenize();
    
    Parser parser(tokens);
    auto stmt = parser.parse();
    
    // CREATE TABLE
    if (auto* create_table = dynamic_cast<CreateTableStmt*>(stmt.get())) {
        catalog->create_table(create_table->table_name, create_table->columns);
        tables[create_table->table_name] = std::vector<Row>();
        
        // Create index for primary key
        auto schema = catalog->get_table(create_table->table_name);
        if (!schema.primary_key.empty()) {
            catalog->add_index(create_table->table_name, schema.primary_key);
        }
        
        return {};
    }
    
    // CREATE INDEX
    if (auto* create_index = dynamic_cast<CreateIndexStmt*>(stmt.get())) {
        catalog->add_index(create_index->table_name, create_index->column);
        
        // Build index from existing data
        std::string idx_key = create_index->table_name + "." + create_index->column;
        indexes[idx_key] = std::make_unique<BTree>();
        
        if (tables.count(create_index->table_name)) {
            Rowid rowid = 0;
            for (const auto& row : tables[create_index->table_name]) {
                auto it = row.find(create_index->column);
                if (it != row.end()) {
                    indexes[idx_key]->insert(it->second, rowid);
                }
                rowid++;
            }
        }
        
        return {};
    }
    
    // Transaction control
    if (auto* txn = dynamic_cast<TransactionStmt*>(stmt.get())) {
        if (txn->kind == "BEGIN") {
            if (in_transaction) {
                throw SQLException("Already in transaction");
            }
            in_transaction = true;
            txn_snapshot = tables;
            return {};
        }
        if (txn->kind == "COMMIT") {
            if (!in_transaction) {
                throw SQLException("No transaction in progress");
            }
            in_transaction = false;
            txn_snapshot.clear();
            return {};
        }
        if (txn->kind == "ROLLBACK") {
            if (!in_transaction) {
                throw SQLException("No transaction in progress");
            }
            tables = txn_snapshot;
            in_transaction = false;
            txn_snapshot.clear();
            return {};
        }
    }
    
    // INSERT
    if (auto* insert = dynamic_cast<InsertStmt*>(stmt.get())) {
        auto schema = catalog->get_table(insert->table_name);
        Row row = build_row(schema, insert->columns, insert->values);
        
        check_primary_key(insert->table_name, row);
        
        Rowid rowid = tables[insert->table_name].size();
        tables[insert->table_name].push_back(row);
        
        update_indexes(insert->table_name, rowid, row);
        
        return {};
    }
    
    // UPDATE
    if (auto* update = dynamic_cast<UpdateStmt*>(stmt.get())) {
        auto& table_rows = tables[update->table_name];
        std::vector<size_t> to_update;
        
        // Find rows to update
        for (size_t i = 0; i < table_rows.size(); i++) {
            if (!update->where || 
                ExprEval::is_truthy(ExprEval::eval(update->where.get(), table_rows[i]))) {
                to_update.push_back(i);
            }
        }
        
        // Update rows
        for (size_t idx : to_update) {
            for (const auto& [col, val] : update->assignments) {
                table_rows[idx][col] = val;
            }
        }
        
        return {};
    }
    
    // DELETE
    if (auto* del = dynamic_cast<DeleteStmt*>(stmt.get())) {
        auto& table_rows = tables[del->table_name];
        std::vector<Row> new_rows;
        
        for (const auto& row : table_rows) {
            if (del->where && !ExprEval::is_truthy(ExprEval::eval(del->where.get(), row))) {
                new_rows.push_back(row);
            } else if (!del->where) {
                // DELETE without WHERE - skip all rows
            } else {
                new_rows.push_back(row);
            }
        }
        
        // If WHERE exists, keep rows that DON'T match
        if (del->where) {
            new_rows.clear();
            for (const auto& row : table_rows) {
                if (!ExprEval::is_truthy(ExprEval::eval(del->where.get(), row))) {
                    new_rows.push_back(row);
                }
            }
        }
        
        table_rows = new_rows;
        return {};
    }
    
    // SELECT
    if (auto* select = dynamic_cast<SelectStmt*>(stmt.get())) {
        return executor->execute(select);
    }
    
    throw SQLException("Unknown statement type");
}

std::string Engine::format_results(const std::vector<Row>& results) {
    if (results.empty()) {
        return "0 rows\n";
    }
    
    std::ostringstream oss;
    
    // Get column names from first row
    std::vector<std::string> columns;
    for (const auto& [col, _] : results[0]) {
        columns.push_back(col);
    }
    std::sort(columns.begin(), columns.end());
    
    // Print header
    for (const auto& col : columns) {
        oss << col << "\t";
    }
    oss << "\n";
    
    // Print rows
    for (const auto& row : results) {
        for (const auto& col : columns) {
            auto it = row.find(col);
            if (it != row.end()) {
                oss << value_to_string(it->second) << "\t";
            } else {
                oss << "NULL\t";
            }
        }
        oss << "\n";
    }
    
    oss << results.size() << " rows\n";
    return oss.str();
}
