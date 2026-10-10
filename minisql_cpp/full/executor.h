#pragma once
#include "common.h"
#include "ast.h"
#include <vector>
#include <memory>

// Forward declaration
class Engine;

// Expression evaluator
class ExprEval {
public:
    static Value eval(const Expr* expr, const Row& row);
    static bool is_truthy(const Value& v);
    static int compare(const Value& a, const Value& b);
};

// Executor for SELECT queries
class Executor {
private:
    Engine* engine;
    
    std::vector<Row> execute_scan(const std::string& table);
    std::vector<Row> execute_filter(const std::vector<Row>& input, const Expr* predicate);
    std::vector<Row> execute_project(const std::vector<Row>& input, 
                                     const std::vector<std::variant<std::string, AggExpr>>& columns,
                                     const std::string& table);
    std::vector<Row> execute_join(const std::vector<Row>& left, const std::string& right_table,
                                  const std::string& left_col, const std::string& right_col);
    std::vector<Row> execute_aggregate(const std::vector<Row>& input,
                                       const std::vector<std::variant<std::string, AggExpr>>& columns,
                                       const std::string& group_by);
    std::vector<Row> execute_sort(const std::vector<Row>& input, 
                                  const std::variant<std::monostate, std::string, AggExpr>& order_by,
                                  bool desc);
    std::vector<Row> execute_limit(const std::vector<Row>& input, int limit);
    
    Value compute_aggregate(const std::vector<Row>& rows, const AggExpr& agg);
    Row qualify_row(const Row& row, const std::string& table);
    
public:
    explicit Executor(Engine* eng) : engine(eng) {}
    
    std::vector<Row> execute(const SelectStmt* stmt);
};
