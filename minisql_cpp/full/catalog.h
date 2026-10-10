#pragma once
#include "ast.h"
#include <vector>
#include <unordered_map>
#include <string>

struct TableSchema {
    std::string name;
    std::vector<ColumnDef> columns;
    std::string primary_key;
    std::vector<std::string> indexes;
    
    int column_index(const std::string& col_name) const;
    std::string column_type(const std::string& col_name) const;
    std::vector<std::string> column_names() const;
    bool has_column(const std::string& col_name) const;
};

class Catalog {
private:
    std::string data_dir;
    std::unordered_map<std::string, TableSchema> tables;
    
    void load();
    void save();
    
public:
    explicit Catalog(const std::string& dir);
    
    void create_table(const std::string& name, const std::vector<ColumnDef>& columns);
    void add_index(const std::string& table, const std::string& column);
    
    bool has_table(const std::string& name) const;
    TableSchema get_table(const std::string& name) const;
    std::vector<std::string> list_tables() const;
    
    std::string heap_path(const std::string& table) const;
};
