// Query executor using Volcano model
#include "executor.h"
#include "engine.h"
#include <algorithm>
#include <unordered_map>

Value ExprEval::eval(const Expr* expr, const Row& row) {
    if (auto* lit = dynamic_cast<const Literal*>(expr)) {
        return lit->value;
    }
    
    if (auto* col_ref = dynamic_cast<const ColumnRef*>(expr)) {
        std::string key = col_ref->table.empty() ? col_ref->name : 
                         (col_ref->table + "." + col_ref->name);
        auto it = row.find(key);
        if (it != row.end()) {
            return it->second;
        }
        it = row.find(col_ref->name);
        if (it != row.end()) {
            return it->second;
        }
        return Value(std::monostate());
    }
    
    if (auto* binop = dynamic_cast<const BinOp*>(expr)) {
        Value left = eval(binop->left.get(), row);
        
        if (binop->op == "IS" || binop->op == "IS NOT") {
            bool left_null = is_null(left);
            bool right_null = is_null(eval(binop->right.get(), row));
            bool result = (binop->op == "IS") ? (left_null == right_null) : (left_null != right_null);
            return Value(static_cast<int64_t>(result));
        }
        
        Value right = eval(binop->right.get(), row);
        
        if (binop->op == "AND") {
            return Value(static_cast<int64_t>(is_truthy(left) && is_truthy(right)));
        }
        if (binop->op == "OR") {
            return Value(static_cast<int64_t>(is_truthy(left) || is_truthy(right)));
        }
        
        if (is_null(left) || is_null(right)) {
            return Value(static_cast<int64_t>(0));
        }
        
        int cmp = compare(left, right);
        bool result = false;
        
        if (binop->op == "=") result = (cmp == 0);
        else if (binop->op == "!=") result = (cmp != 0);
        else if (binop->op == "<") result = (cmp < 0);
        else if (binop->op == "<=") result = (cmp <= 0);
        else if (binop->op == ">") result = (cmp > 0);
        else if (binop->op == ">=") result = (cmp >= 0);
        
        return Value(static_cast<int64_t>(result));
    }
    
    return Value(std::monostate());
}

bool ExprEval::is_truthy(const Value& v) {
    if (is_null(v)) return false;
    if (std::holds_alternative<int64_t>(v)) return std::get<int64_t>(v) != 0;
    if (std::holds_alternative<double>(v)) return std::get<double>(v) != 0.0;
    if (std::holds_alternative<std::string>(v)) return !std::get<std::string>(v).empty();
    return false;
}

int ExprEval::compare(const Value& a, const Value& b) {
    if (a.index() != b.index()) {
        return static_cast<int>(a.index()) - static_cast<int>(b.index());
    }
    
    if (std::holds_alternative<int64_t>(a)) {
        int64_t av = std::get<int64_t>(a);
        int64_t bv = std::get<int64_t>(b);
        return (av < bv) ? -1 : (av > bv) ? 1 : 0;
    }
    
    if (std::holds_alternative<double>(a)) {
        double av = std::get<double>(a);
        double bv = std::get<double>(b);
        return (av < bv) ? -1 : (av > bv) ? 1 : 0;
    }
    
    if (std::holds_alternative<std::string>(a)) {
        return std::get<std::string>(a).compare(std::get<std::string>(b));
    }
    
    return 0;
}

Row Executor::qualify_row(const Row& row, const std::string& table) {
    Row qualified;
    for (const auto& [key, val] : row) {
        qualified[key] = val;
        qualified[table + "." + key] = val;
    }
    return qualified;
}

std::vector<Row> Executor::execute_scan(const std::string& table) {
    std::vector<Row> results;
    
    auto rows = engine->scan_table(table);
    for (const auto& row : rows) {
        results.push_back(qualify_row(row, table));
    }
    
    return results;
}

std::vector<Row> Executor::execute_filter(const std::vector<Row>& input, const Expr* predicate) {
    std::vector<Row> results;
    
    for (const auto& row : input) {
        Value result = ExprEval::eval(predicate, row);
        if (ExprEval::is_truthy(result)) {
            results.push_back(row);
        }
    }
    
    return results;
}

std::vector<Row> Executor::execute_project(const std::vector<Row>& input,
                                          const std::vector<std::variant<std::string, AggExpr>>& columns,
                                          const std::string& table) {
    std::vector<Row> results;
    
    for (const auto& row : input) {
        Row projected;
        
        for (const auto& col : columns) {
            if (std::holds_alternative<std::string>(col)) {
                std::string col_name = std::get<std::string>(col);
                
                if (col_name == "*") {
                    projected = row;
                    break;
                }
                
                auto it = row.find(col_name);
                if (it != row.end()) {
                    projected[col_name] = it->second;
                } else {
                    it = row.find(table + "." + col_name);
                    if (it != row.end()) {
                        projected[col_name] = it->second;
                    }
                }
            }
        }
        
        results.push_back(projected);
    }
    
    return results;
}

std::vector<Row> Executor::execute_join(const std::vector<Row>& left, const std::string& right_table,
                                       const std::string& left_col, const std::string& right_col) {
    std::vector<Row> results;
    std::vector<Row> right = execute_scan(right_table);
    
    for (const auto& left_row : left) {
        auto lit = left_row.find(left_col);
        if (lit == left_row.end() || is_null(lit->second)) continue;
        
        for (const auto& right_row : right) {
            auto rit = right_row.find(right_col);
            if (rit == right_row.end() || is_null(rit->second)) continue;
            
            if (ExprEval::compare(lit->second, rit->second) == 0) {
                Row joined = right_row;
                for (const auto& [k, v] : left_row) {
                    joined[k] = v;
                }
                results.push_back(joined);
            }
        }
    }
    
    return results;
}

Value Executor::compute_aggregate(const std::vector<Row>& rows, const AggExpr& agg) {
    if (agg.func == "COUNT") {
        if (agg.arg == "*") {
            return Value(static_cast<int64_t>(rows.size()));
        }
        
        int64_t count = 0;
        for (const auto& row : rows) {
            auto it = row.find(agg.arg);
            if (it != row.end() && !is_null(it->second)) {
                count++;
            }
        }
        return Value(count);
    }
    
    if (agg.func == "SUM" || agg.func == "AVG") {
        double sum = 0.0;
        int count = 0;
        
        for (const auto& row : rows) {
            auto it = row.find(agg.arg);
            if (it != row.end() && !is_null(it->second)) {
                if (std::holds_alternative<int64_t>(it->second)) {
                    sum += std::get<int64_t>(it->second);
                } else if (std::holds_alternative<double>(it->second)) {
                    sum += std::get<double>(it->second);
                }
                count++;
            }
        }
        
        if (agg.func == "SUM") return Value(sum);
        return Value(count > 0 ? sum / count : 0.0);
    }
    
    if (agg.func == "MIN" || agg.func == "MAX") {
        Value result = Value{std::monostate()};
        
        for (const auto& row : rows) {
            auto it = row.find(agg.arg);
            if (it != row.end() && !is_null(it->second)) {
                if (is_null(result)) {
                    result = it->second;
                } else {
                    int cmp = ExprEval::compare(it->second, result);
                    if ((agg.func == "MIN" && cmp < 0) || (agg.func == "MAX" && cmp > 0)) {
                        result = it->second;
                    }
                }
            }
        }
        
        return result;
    }
    
    return Value(std::monostate());
}

std::vector<Row> Executor::execute_aggregate(const std::vector<Row>& input,
                                            const std::vector<std::variant<std::string, AggExpr>>& columns,
                                            const std::string& group_by) {
    std::vector<Row> results;
    
    if (group_by.empty()) {
        Row result_row;
        
        for (const auto& col : columns) {
            if (std::holds_alternative<AggExpr>(col)) {
                const AggExpr& agg = std::get<AggExpr>(col);
                std::string key = agg.func + "(" + agg.arg + ")";
                result_row[key] = compute_aggregate(input, agg);
            }
        }
        
        results.push_back(result_row);
    } else {
        std::unordered_map<std::string, std::vector<Row>> groups;
        
        for (const auto& row : input) {
            auto it = row.find(group_by);
            std::string group_key = is_null(it->second) ? "NULL" : value_to_string(it->second);
            groups[group_key].push_back(row);
        }
        
        for (const auto& [group_key, group_rows] : groups) {
            Row result_row;
            result_row[group_by] = group_rows[0].at(group_by);
            
            for (const auto& col : columns) {
                if (std::holds_alternative<AggExpr>(col)) {
                    const AggExpr& agg = std::get<AggExpr>(col);
                    std::string key = agg.func + "(" + agg.arg + ")";
                    result_row[key] = compute_aggregate(group_rows, agg);
                }
            }
            
            results.push_back(result_row);
        }
    }
    
    return results;
}

std::vector<Row> Executor::execute_sort(const std::vector<Row>& input,
                                       const std::variant<std::monostate, std::string, AggExpr>& order_by,
                                       bool desc) {
    std::vector<Row> results = input;
    
    if (std::holds_alternative<std::string>(order_by)) {
        std::string key = std::get<std::string>(order_by);
        
        std::sort(results.begin(), results.end(), [&](const Row& a, const Row& b) {
            auto ita = a.find(key);
            auto itb = b.find(key);
            
            if (ita == a.end() || itb == b.end()) return false;
            
            int cmp = ExprEval::compare(ita->second, itb->second);
            return desc ? (cmp > 0) : (cmp < 0);
        });
    }
    
    return results;
}

std::vector<Row> Executor::execute_limit(const std::vector<Row>& input, int limit) {
    if (limit < 0 || input.size() <= static_cast<size_t>(limit)) {
        return input;
    }
    
    return std::vector<Row>(input.begin(), input.begin() + limit);
}

std::vector<Row> Executor::execute(const SelectStmt* stmt) {
    std::vector<Row> rows = execute_scan(stmt->table);
    
    if (stmt->where) {
        rows = execute_filter(rows, stmt->where.get());
    }
    
    if (stmt->join) {
        rows = execute_join(rows, stmt->join->table,
                           stmt->join->left_col->name,
                           stmt->join->right_col->name);
    }
    
    bool has_aggregate = false;
    for (const auto& col : stmt->columns) {
        if (std::holds_alternative<AggExpr>(col)) {
            has_aggregate = true;
            break;
        }
    }
    
    if (has_aggregate) {
        rows = execute_aggregate(rows, stmt->columns, stmt->group_by);
    } else {
        rows = execute_project(rows, stmt->columns, stmt->table);
    }
    
    if (!std::holds_alternative<std::monostate>(stmt->order_by)) {
        rows = execute_sort(rows, stmt->order_by, stmt->order_desc);
    }
    
    if (stmt->limit > 0) {
        rows = execute_limit(rows, stmt->limit);
    }
    
    return rows;
}
