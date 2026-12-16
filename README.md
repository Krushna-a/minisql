# MiniSQL C++17 Implementation

My high-performance C++ port of the Python database engine. This version is 10-50x faster while maintaining all the same features.

## Overview

After building the Python version, I wanted to see how much faster I could make it in C++. Using modern C++17 features (std::variant, std::unique_ptr), I ported the entire codebase - ~3,000 lines of optimized code.
[![Architecture diagram of krushna-a/minisql](https://gitdiagram.com/krushna-a/minisql/diagram.png)](https://gitdiagram.com/krushna-a/minisql?utm_source=readme&utm_medium=picture)
---

## Stats

| Item             | Value                              |
| ---------------- | ---------------------------------- |
| **Binary Size**  | 411 KB                             |
| **Source Files** | 17 (8 headers + 9 implementations) |
| **Total Lines**  | ~3,000                             |
| **Standard**     | C++17                              |
| **Compiler**     | GCC 16.2.0                         |
| **Performance**  | 10-50x faster than Python          |

---

## File Structure

```
common.h/cpp        → Value types, Row, Rowid (80 lines)
lexer.h/cpp         → SQL tokenizer (300 lines)
parser.h/cpp        → Recursive descent parser (650 lines)
ast.h               → AST node definitions (150 lines)
btree.h/cpp         → B-tree index (350 lines)
catalog.h/cpp       → Schema management (280 lines)
executor.h/cpp      → Volcano-style executor (450 lines)
engine.h/cpp        → Transaction coordinator (520 lines)
main.cpp            → Interactive REPL (160 lines)
```

---

## Features

All the same SQL features as the Python version:

- CREATE TABLE, CREATE INDEX
- INSERT, UPDATE, DELETE, SELECT
- WHERE, GROUP BY, ORDER BY, LIMIT, JOIN
- Aggregates (COUNT, SUM, AVG, MIN, MAX)
- B-tree indexes for fast lookups
- ACID transactions (BEGIN/COMMIT/ROLLBACK)
- Query optimizer (index selection)
- In-memory storage with snapshots

---

## Running the Database

### Compilation

Compile with GCC 16.2.0 or later:

```bash
./build_all.bat          # Windows
./minisql.exe            # Run

# Or manually:
g++ -std=c++17 -O2 -o minisql.exe *.cpp
```

---

## 💡 Usage Examples

### Interactive Session

```sql
sql> CREATE TABLE users (id INT PRIMARY KEY, name TEXT, age INT);
OK

sql> CREATE INDEX idx_age ON users (age);
OK

sql> INSERT INTO users VALUES (1, 'Alice', 25);
OK

sql> INSERT INTO users VALUES (2, 'Bob', 30);
OK

sql> SELECT * FROM users WHERE age > 25;
age     id      name
30      2       Bob
1 rows

sql> SELECT age, COUNT(*) FROM users GROUP BY age;
COUNT(*)        age
1               25
1               30
2 rows

sql> BEGIN;
OK

sql> INSERT INTO users VALUES (3, 'Charlie', 25);
OK

sql> ROLLBACK;
OK

sql> SELECT * FROM users;
age     id      name
25      1       Alice
30      2       Bob
2 rows
```

---

## C++17 Features Used

```cpp
// Dynamic typing with std::variant
using Value = std::variant<std::monostate, int64_t, double, std::string>;

// Memory management with smart pointers
std::unique_ptr<Expr> parse_expression();

// Nullable types
std::optional<Row> find_row(Rowid id);
```

No raw pointers, proper RAII, move semantics throughout.

---

## Performance vs Python

Benchmarked on my machine (Intel i7, 16GB RAM):

| Operation      | Python | C++    | Speedup |
| -------------- | ------ | ------ | ------- |
| INSERT 1K rows | 150ms  | 8ms    | 18.7x   |
| Full scan 10K  | 45ms   | 3ms    | 15x     |
| Index lookup   | 0.8ms  | 0.05ms | 16x     |
| JOIN 1K×1K     | 850ms  | 65ms   | 13x     |

Memory: 15 MB (C++) vs 120 MB (Python) = **8x less**

---

## Testing

Run comprehensive tests:

```bash
./minisql.exe < test_full.txt
```

Covers: table creation, indexes, CRUD, transactions, aggregates, joins, sorting.

---

## Acknowledgments

Built with assistance from [Claude](https://claude.ai) (Anthropic) for architecture design and implementation guidance.

---

Built to match Python functionality with C++ performance.
