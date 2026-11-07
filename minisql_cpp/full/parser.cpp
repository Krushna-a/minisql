// Query parser with error handling
#include "parser.h"
#include <algorithm>
#include <stdexcept>

Parser::Parser(const std::vector<Token>& toks) : tokens(toks), pos(0) {}

const Token& Parser::peek(size_t offset) const {
    size_t idx = std::min(pos + offset, tokens.size() - 1);
    return tokens[idx];
}

const Token& Parser::advance() {
    if (pos < tokens.size() - 1) {
        return tokens[pos++];
    }
    return tokens.back();
}

bool Parser::check_keyword(const std::string& kw) const {
    return peek().type == TokType::KEYWORD && peek().value == kw;
}

bool Parser::check_punct(const std::string& p) const {
    return peek().type == TokType::PUNCT && peek().value == p;
}

void Parser::expect_keyword(const std::string& kw) {
    if (!check_keyword(kw)) {
        throw SQLException("Expected keyword " + kw);
    }
    advance();
}

void Parser::expect_punct(const std::string& p) {
    if (!check_punct(p)) {
        throw SQLException("Expected punctuation " + p);
    }
    advance();
}

std::string Parser::expect_ident() {
    if (peek().type != TokType::IDENT && peek().type != TokType::KEYWORD) {
        throw SQLException("Expected identifier");
    }
    return advance().text;
}

// Expression parsing with precedence
std::unique_ptr<Expr> Parser::parse_or_expr() {
    auto left = parse_and_expr();
    
    while (check_keyword("OR")) {
        advance();
        auto right = parse_and_expr();
        left = std::make_unique<BinOp>(std::move(left), "OR", std::move(right));
    }
    
    return left;
}

std::unique_ptr<Expr> Parser::parse_and_expr() {
    auto left = parse_comparison_expr();
    
    while (check_keyword("AND")) {
        advance();
        auto right = parse_comparison_expr();
        left = std::make_unique<BinOp>(std::move(left), "AND", std::move(right));
    }
    
    return left;
}

std::unique_ptr<Expr> Parser::parse_comparison_expr() {
    auto left = parse_primary_expr();
    
    if (peek().type == TokType::OP) {
        std::string op = advance().value;
        auto right = parse_primary_expr();
        return std::make_unique<BinOp>(std::move(left), op, std::move(right));
    }
    
    if (check_keyword("IS")) {
        advance();
        bool is_not = false;
        if (check_keyword("NOT")) {
            advance();
            is_not = true;
        }
        expect_keyword("NULL");
        auto null_lit = std::make_unique<Literal>(Value(std::monostate()));
        return std::make_unique<BinOp>(std::move(left), is_not ? "IS NOT" : "IS", std::move(null_lit));
    }
    
    return left;
}

std::unique_ptr<Expr> Parser::parse_primary_expr() {
    // NULL
    if (check_keyword("NULL")) {
        advance();
        return std::make_unique<Literal>(Value(std::monostate()));
    }
    
    // Number
    if (peek().type == TokType::NUMBER) {
        return std::make_unique<Literal>(parse_literal());
    }
    
    // String
    if (peek().type == TokType::STRING) {
        return std::make_unique<Literal>(parse_literal());
    }
    
    // Column reference
    if (peek().type == TokType::IDENT) {
        return parse_column_ref();
    }
    
    // Parenthesized expression
    if (check_punct("(")) {
        advance();
        auto expr = parse_or_expr();
        expect_punct(")");
        return expr;
    }
    
    throw SQLException("Expected expression");
}

std::unique_ptr<ColumnRef> Parser::parse_column_ref() {
    std::string first = expect_ident();
    
    if (check_punct(".")) {
        advance();
        std::string second = expect_ident();
        return std::make_unique<ColumnRef>(second, first);
    }
    
    return std::make_unique<ColumnRef>(first);
}

Value Parser::parse_literal() {
    if (peek().type == TokType::NUMBER) {
        std::string num = advance().value;
        if (num.find('.') != std::string::npos) {
            return Value(std::stod(num));
        }
        return Value(static_cast<int64_t>(std::stoll(num)));
    }
    
    if (peek().type == TokType::STRING) {
        return Value(advance().value);
    }
    
    if (check_keyword("NULL")) {
        advance();
        return Value(std::monostate());
    }
    
    if (check_keyword("TRUE")) {
        advance();
        return Value(static_cast<int64_t>(1));
    }
    
    if (check_keyword("FALSE")) {
        advance();
        return Value(static_cast<int64_t>(0));
    }
    
    throw SQLException("Expected literal value");
}

// Main parse entry point
std::unique_ptr<Statement> Parser::parse() {
    if (check_keyword("CREATE")) {
        return parse_create();
    }
    if (check_keyword("INSERT")) {
        return parse_insert();
    }
    if (check_keyword("UPDATE")) {
        return parse_update();
    }
    if (check_keyword("DELETE")) {
        return parse_delete();
    }
    if (check_keyword("SELECT")) {
        return parse_select();
    }
    if (check_keyword("BEGIN")) {
        advance();
        if (check_keyword("TRANSACTION")) advance();
        return std::make_unique<TransactionStmt>("BEGIN");
    }
    if (check_keyword("COMMIT")) {
        advance();
        return std::make_unique<TransactionStmt>("COMMIT");
    }
    if (check_keyword("ROLLBACK")) {
        advance();
        return std::make_unique<TransactionStmt>("ROLLBACK");
    }
    
    throw SQLException("Unknown statement type");
}

// CREATE statement
std::unique_ptr<Statement> Parser::parse_create() {
    expect_keyword("CREATE");
    
    if (check_keyword("TABLE")) {
        return parse_create_table();
    }
    if (check_keyword("INDEX")) {
        return parse_create_index();
    }
    
    throw SQLException("Expected TABLE or INDEX after CREATE");
}

std::unique_ptr<Statement> Parser::parse_create_table() {
    expect_keyword("TABLE");
    std::string table_name = expect_ident();
    
    expect_punct("(");
    
    std::vector<ColumnDef> columns;
    columns.push_back(parse_column_def());
    
    while (check_punct(",")) {
        advance();
        columns.push_back(parse_column_def());
    }
    
    expect_punct(")");
    
    return std::make_unique<CreateTableStmt>(table_name, columns);
}

ColumnDef Parser::parse_column_def() {
    std::string name = expect_ident();
    std::string type = expect_ident();
    
    bool primary_key = false;
    if (check_keyword("PRIMARY")) {
        advance();
        expect_keyword("KEY");
        primary_key = true;
    }
    
    return ColumnDef(name, type, primary_key);
}

std::unique_ptr<Statement> Parser::parse_create_index() {
    expect_keyword("INDEX");
    std::string index_name = expect_ident();
    expect_keyword("ON");
    std::string table_name = expect_ident();
    expect_punct("(");
    std::string column = expect_ident();
    expect_punct(")");
    
    return std::make_unique<CreateIndexStmt>(index_name, table_name, column);
}

// INSERT statement
std::unique_ptr<Statement> Parser::parse_insert() {
    expect_keyword("INSERT");
    expect_keyword("INTO");
    std::string table_name = expect_ident();
    
    std::vector<std::string> columns;
    if (check_punct("(")) {
        advance();
        columns.push_back(expect_ident());
        while (check_punct(",")) {
            advance();
            columns.push_back(expect_ident());
        }
        expect_punct(")");
    }
    
    expect_keyword("VALUES");
    expect_punct("(");
    
    std::vector<Value> values;
    values.push_back(parse_literal());
    
    while (check_punct(",")) {
        advance();
        values.push_back(parse_literal());
    }
    
    expect_punct(")");
    
    return std::make_unique<InsertStmt>(table_name, columns, values);
}

// UPDATE statement
std::unique_ptr<Statement> Parser::parse_update() {
    expect_keyword("UPDATE");
    std::string table_name = expect_ident();
    expect_keyword("SET");
    
    std::unordered_map<std::string, Value> assignments;
    
    // Parse first assignment
    std::string col = expect_ident();
    expect_punct("=");
    Value val = parse_literal();
    assignments[col] = val;
    
    // Parse additional assignments
    while (check_punct(",")) {
        advance();
        col = expect_ident();
        expect_punct("=");
        val = parse_literal();
        assignments[col] = val;
    }
    
    std::unique_ptr<Expr> where;
    if (check_keyword("WHERE")) {
        advance();
        where = parse_or_expr();
    }
    
    return std::make_unique<UpdateStmt>(table_name, assignments, std::move(where));
}

// DELETE statement
std::unique_ptr<Statement> Parser::parse_delete() {
    expect_keyword("DELETE");
    expect_keyword("FROM");
    std::string table_name = expect_ident();
    
    std::unique_ptr<Expr> where;
    if (check_keyword("WHERE")) {
        advance();
        where = parse_or_expr();
    }
    
    return std::make_unique<DeleteStmt>(table_name, std::move(where));
}

// SELECT statement
std::unique_ptr<Statement> Parser::parse_select() {
    expect_keyword("SELECT");
    
    auto stmt = std::make_unique<SelectStmt>();
    stmt->columns = parse_select_list();
    
    expect_keyword("FROM");
    stmt->table = expect_ident();
    
    // JOIN
    if (check_keyword("JOIN") || check_keyword("INNER")) {
        stmt->join = parse_join();
    }
    
    // WHERE
    if (check_keyword("WHERE")) {
        advance();
        stmt->where = parse_or_expr();
    }
    
    // GROUP BY
    if (check_keyword("GROUP")) {
        advance();
        expect_keyword("BY");
        stmt->group_by = parse_qualified_ident();
    }
    
    // ORDER BY
    if (check_keyword("ORDER")) {
        advance();
        expect_keyword("BY");
        
        auto item = parse_select_item();
        if (std::holds_alternative<std::string>(item)) {
            stmt->order_by = std::get<std::string>(item);
        } else {
            stmt->order_by = std::get<AggExpr>(item);
        }
        
        if (check_keyword("DESC")) {
            advance();
            stmt->order_desc = true;
        } else if (check_keyword("ASC")) {
            advance();
        }
    }
    
    // LIMIT
    if (check_keyword("LIMIT")) {
        advance();
        if (peek().type != TokType::NUMBER) {
            throw SQLException("Expected number after LIMIT");
        }
        stmt->limit = std::stoi(advance().value);
    }
    
    return stmt;
}

std::vector<std::variant<std::string, AggExpr>> Parser::parse_select_list() {
    std::vector<std::variant<std::string, AggExpr>> columns;
    
    if (check_punct("*")) {
        advance();
        columns.push_back(std::string("*"));
        return columns;
    }
    
    columns.push_back(parse_select_item());
    
    while (check_punct(",")) {
        advance();
        columns.push_back(parse_select_item());
    }
    
    return columns;
}

std::variant<std::string, AggExpr> Parser::parse_select_item() {
    // Check for aggregate function
    if (peek().type == TokType::KEYWORD) {
        std::string func = peek().value;
        if (func == "COUNT" || func == "SUM" || func == "AVG" || func == "MIN" || func == "MAX") {
            if (peek(1).type == TokType::PUNCT && peek(1).value == "(") {
                advance();  // function name
                advance();  // (
                
                std::string arg;
                if (check_punct("*")) {
                    if (func != "COUNT") {
                        throw SQLException("Only COUNT(*) is allowed");
                    }
                    advance();
                    arg = "*";
                } else {
                    arg = parse_qualified_ident();
                }
                
                expect_punct(")");
                return AggExpr(func, arg);
            }
        }
    }
    
    return parse_qualified_ident();
}

std::string Parser::parse_qualified_ident() {
    std::string first = expect_ident();
    
    if (check_punct(".")) {
        advance();
        std::string second = expect_ident();
        return first + "." + second;
    }
    
    return first;
}

std::unique_ptr<JoinClause> Parser::parse_join() {
    if (check_keyword("INNER")) {
        advance();
    }
    expect_keyword("JOIN");
    
    std::string table = expect_ident();
    expect_keyword("ON");
    
    auto left = parse_column_ref();
    
    if (peek().type != TokType::OP || peek().value != "=") {
        throw SQLException("Expected = in JOIN condition");
    }
    advance();
    
    auto right = parse_column_ref();
    
    return std::make_unique<JoinClause>(table, std::move(left), std::move(right));
}
