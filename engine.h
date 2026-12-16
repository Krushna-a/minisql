#pragma once
#include "common.h"
#include "catalog.h"
#include "btree.h"
#include "executor.h"
#include <memory>
#include <unordered_map>

class Engine {
private:
    std::unique_ptr<Catalog> catalog;
    
public:
    std::unique_ptr<Executor> executor;
    
    // In-memory storage (simplified - no persistence)
    std::unordered_map<std::string, std::vector<Row>> tables;
    std::unordered_map<std::string, std::unique_ptr<BTree>> indexes;
    
    bool in_transaction;
    std::unordered_map<std::string, std::vector<Row>> txn_snapshot;
    
    void check_primary_key(const std::string& table, const Row& row);
    void update_indexes(const std::string& table, Rowid rowid, const Row& row);
    Row build_row(const TableSchema& schema, const std::vector<std::string>& columns,
                 const std::vector<Value>& values);
    
public:
    explicit Engine(const std::string& data_dir);
    
    std::vector<Row> execute_sql(const std::string& sql);
    std::vector<Row> scan_table(const std::string& table);
    
    std::string format_results(const std::vector<Row>& results);
    
    friend class Executor;
};
