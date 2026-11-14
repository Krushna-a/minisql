// Schema catalog management
#include "catalog.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <direct.h>  // For _mkdir on Windows

int TableSchema::column_index(const std::string& col_name) const {
    for (size_t i = 0; i < columns.size(); i++) {
        if (columns[i].name == col_name) return static_cast<int>(i);
    }
    return -1;
}

std::string TableSchema::column_type(const std::string& col_name) const {
    for (const auto& col : columns) {
        if (col.name == col_name) return col.type;
    }
    return "";
}

std::vector<std::string> TableSchema::column_names() const {
    std::vector<std::string> names;
    for (const auto& col : columns) {
        names.push_back(col.name);
    }
    return names;
}

bool TableSchema::has_column(const std::string& col_name) const {
    return column_index(col_name) != -1;
}

Catalog::Catalog(const std::string& dir) : data_dir(dir) {
    // Create directory if it doesn't exist
    _mkdir(dir.c_str());
    
    load();
}

void Catalog::load() {
    std::ifstream in(data_dir + "/catalog.txt");
    if (!in) return;
    
    std::string line;
    while (std::getline(in, line)) {
        if (line == "TABLE") {
            TableSchema schema;
            std::getline(in, schema.name);
            std::getline(in, schema.primary_key);
            
            int num_cols;
            in >> num_cols;
            in.ignore();
            
            for (int i = 0; i < num_cols; i++) {
                std::string col_name, col_type;
                bool pk;
                in >> col_name >> col_type >> pk;
                in.ignore();
                schema.columns.push_back(ColumnDef(col_name, col_type, pk));
            }
            
            int num_idx;
            in >> num_idx;
            in.ignore();
            
            for (int i = 0; i < num_idx; i++) {
                std::string idx;
                std::getline(in, idx);
                schema.indexes.push_back(idx);
            }
            
            tables[schema.name] = schema;
        }
    }
}

void Catalog::save() {
    std::ofstream out(data_dir + "/catalog.txt");
    if (!out) return;
    
    for (const auto& [name, schema] : tables) {
        out << "TABLE\n";
        out << schema.name << "\n";
        out << schema.primary_key << "\n";
        out << schema.columns.size() << "\n";
        
        for (const auto& col : schema.columns) {
            out << col.name << " " << col.type << " " << col.primary_key << "\n";
        }
        
        out << schema.indexes.size() << "\n";
        for (const auto& idx : schema.indexes) {
            out << idx << "\n";
        }
    }
}

void Catalog::create_table(const std::string& name, const std::vector<ColumnDef>& columns) {
    if (tables.count(name)) {
        throw SQLException("Table already exists: " + name);
    }
    
    TableSchema schema;
    schema.name = name;
    schema.columns = columns;
    
    for (const auto& col : columns) {
        if (col.primary_key) {
            schema.primary_key = col.name;
            break;
        }
    }
    
    tables[name] = schema;
    save();
}

void Catalog::add_index(const std::string& table, const std::string& column) {
    if (!tables.count(table)) {
        throw SQLException("Table not found: " + table);
    }
    
    auto& schema = tables[table];
    if (std::find(schema.indexes.begin(), schema.indexes.end(), column) == schema.indexes.end()) {
        schema.indexes.push_back(column);
        save();
    }
}

bool Catalog::has_table(const std::string& name) const {
    return tables.count(name) > 0;
}

TableSchema Catalog::get_table(const std::string& name) const {
    auto it = tables.find(name);
    if (it == tables.end()) {
        throw SQLException("Table not found: " + name);
    }
    return it->second;
}

std::vector<std::string> Catalog::list_tables() const {
    std::vector<std::string> names;
    for (const auto& [name, _] : tables) {
        names.push_back(name);
    }
    return names;
}

std::string Catalog::heap_path(const std::string& table) const {
    return data_dir + "/" + table + ".heap";
}
