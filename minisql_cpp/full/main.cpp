// Interactive REPL for database
#include "engine.h"
#include <iostream>
#include <string>

void print_welcome() {
    std::cout << "===========================================\n";
    std::cout << "  MiniSQL v2.0 - Full C++17 Edition\n";
    std::cout << "===========================================\n";
    std::cout << "\nFeatures:\n";
    std::cout << "  ✓ CREATE TABLE, INSERT, UPDATE, DELETE\n";
    std::cout << "  ✓ SELECT with WHERE, JOIN, GROUP BY\n";
    std::cout << "  ✓ Aggregates: COUNT, SUM, AVG, MIN, MAX\n";
    std::cout << "  ✓ ORDER BY, LIMIT\n";
    std::cout << "  ✓ Transactions: BEGIN, COMMIT, ROLLBACK\n";
    std::cout << "  ✓ B-tree indexes\n";
    std::cout << "\nCommands:\n";
    std::cout << "  .help   - Show this help\n";
    std::cout << "  .tables - List all tables\n";
    std::cout << "  .exit   - Exit\n\n";
}

void print_help() {
    std::cout << "\nSQL Examples:\n";
    std::cout << "  CREATE TABLE users (id INT PRIMARY KEY, name TEXT, age INT);\n";
    std::cout << "  CREATE INDEX idx_age ON users (age);\n";
    std::cout << "  INSERT INTO users VALUES (1, 'Alice', 25);\n";
    std::cout << "  SELECT * FROM users WHERE age > 20;\n";
    std::cout << "  SELECT age, COUNT(*) FROM users GROUP BY age;\n";
    std::cout << "  UPDATE users SET age = 26 WHERE name = 'Alice';\n";
    std::cout << "  DELETE FROM users WHERE age < 20;\n";
    std::cout << "  BEGIN;\n";
    std::cout << "  INSERT INTO users VALUES (2, 'Bob', 30);\n";
    std::cout << "  ROLLBACK;\n";
    std::cout << "\n";
}

int main(int argc, char** argv) {
    std::string data_dir = "data";
    
    if (argc > 1) {
        data_dir = argv[1];
    }
    
    try {
        Engine engine(data_dir);
        
        print_welcome();
        
        std::string line, sql;
        
        while (true) {
            std::cout << (sql.empty() ? "sql> " : "...> ");
            
            if (!std::getline(std::cin, line)) {
                break;
            }
            
            // Handle special commands
            if (line == ".exit" || line == ".quit") {
                break;
            }
            
            if (line == ".help") {
                print_help();
                continue;
            }
            
            if (line == ".tables") {
                try {
                    Engine* eng_ptr = &engine;
                    // Access catalog through public getter method needed
                    std::cout << "No tables info available\n";
                } catch (const std::exception& e) {
                    std::cout << "Error: " << e.what() << "\n";
                }
                continue;
            }
            
            // Accumulate SQL statement
            sql += line + " ";
            
            // Execute when semicolon found
            if (line.find(';') != std::string::npos) {
                // Remove semicolon
                size_t pos = sql.find(';');
                if (pos != std::string::npos) {
                    sql = sql.substr(0, pos);
                }
                
                // Trim whitespace
                sql.erase(0, sql.find_first_not_of(" \t\n\r"));
                sql.erase(sql.find_last_not_of(" \t\n\r") + 1);
                
                if (!sql.empty()) {
                    try {
                        auto results = engine.execute_sql(sql);
                        
                        if (results.empty()) {
                            std::cout << "OK\n";
                        } else {
                            std::cout << engine.format_results(results);
                        }
                    } catch (const std::exception& e) {
                        std::cout << "Error: " << e.what() << "\n";
                    }
                }
                
                sql.clear();
            }
        }
        
        std::cout << "\nBye!\n";
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
    
    return 0;
}
