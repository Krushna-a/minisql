#pragma once
#include "common.h"
#include <memory>
#include <vector>

// Forward declarations
struct Expr;
struct ColumnRef;
struct Literal;
struct BinOp;

// Expression base
struct Expr {
    virtual ~Expr() = default;
};

// Column reference (e.g., "age", "users.age")
struct ColumnRef : Expr {
    std::string table;  // empty if unqualified
    std::string name;
    
    ColumnRef(const std::string& n, const std::string& t = "")
        : table(t), name(n) {}
};

// Literal value
struct Literal : Expr {
    Value value;
    
    explicit Literal(const Value& v) : value(v) {}
};

// Binary operation
struct BinOp : Expr {
    std::unique_ptr<Expr> left;
    std::string op;
    std::unique_ptr<Expr> right;
    
    BinOp(std::unique_ptr<Expr> l, const std::string& o, std::unique_ptr<Expr> r)
        : left(std::move(l)), op(o), right(std::move(r)) {}
};

// Aggregate expression (e.g., COUNT(*), SUM(age))
struct AggExpr {
    std::string func;  // COUNT, SUM, AVG, MIN, MAX
    std::string arg;   // column name or "*"
    
    AggExpr(const std::string& f, const std::string& a)
        : func(f), arg(a) {}
};

// Column definition (for CREATE TABLE)
struct ColumnDef {
    std::string name;
    std::string type;
    bool primary_key;
    
    ColumnDef(const std::string& n, const std::string& t, bool pk = false)
        : name(n), type(t), primary_key(pk) {}
};

// JOIN clause
struct JoinClause {
    std::string table;
    std::unique_ptr<ColumnRef> left_col;
    std::unique_ptr<ColumnRef> right_col;
    
    JoinClause(const std::string& t, std::unique_ptr<ColumnRef> l, std::unique_ptr<ColumnRef> r)
        : table(t), left_col(std::move(l)), right_col(std::move(r)) {}
};

// Statement base
struct Statement {
    virtual ~Statement() = default;
};

// CREATE TABLE statement
struct CreateTableStmt : Statement {
    std::string table_name;
    std::vector<ColumnDef> columns;
    
    CreateTableStmt(const std::string& name, const std::vector<ColumnDef>& cols)
        : table_name(name), columns(cols) {}
};

// CREATE INDEX statement
struct CreateIndexStmt : Statement {
    std::string index_name;
    std::string table_name;
    std::string column;
    
    CreateIndexStmt(const std::string& idx, const std::string& tbl, const std::string& col)
        : index_name(idx), table_name(tbl), column(col) {}
};

// INSERT statement
struct InsertStmt : Statement {
    std::string table_name;
    std::vector<std::string> columns;
    std::vector<Value> values;
    
    InsertStmt(const std::string& table, const std::vector<std::string>& cols, const std::vector<Value>& vals)
        : table_name(table), columns(cols), values(vals) {}
};

// UPDATE statement
struct UpdateStmt : Statement {
    std::string table_name;
    std::unordered_map<std::string, Value> assignments;
    std::unique_ptr<Expr> where;
    
    UpdateStmt(const std::string& table, const std::unordered_map<std::string, Value>& assign, std::unique_ptr<Expr> w)
        : table_name(table), assignments(assign), where(std::move(w)) {}
};

// DELETE statement
struct DeleteStmt : Statement {
    std::string table_name;
    std::unique_ptr<Expr> where;
    
    DeleteStmt(const std::string& table, std::unique_ptr<Expr> w)
        : table_name(table), where(std::move(w)) {}
};

// SELECT statement
struct SelectStmt : Statement {
    std::vector<std::variant<std::string, AggExpr>> columns;
    std::string table;
    std::unique_ptr<JoinClause> join;
    std::unique_ptr<Expr> where;
    std::string group_by;
    std::variant<std::monostate, std::string, AggExpr> order_by;
    bool order_desc;
    int limit;
    
    SelectStmt()
        : order_desc(false), limit(-1) {}
};

// Transaction statement
struct TransactionStmt : Statement {
    std::string kind;  // BEGIN, COMMIT, ROLLBACK
    
    explicit TransactionStmt(const std::string& k) : kind(k) {}
};
