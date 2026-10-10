#pragma once
#include "lexer.h"
#include "ast.h"
#include <memory>

class Parser {
private:
    std::vector<Token> tokens;
    size_t pos;
    
    const Token& peek(size_t offset = 0) const;
    const Token& advance();
    bool check_keyword(const std::string& kw) const;
    bool check_punct(const std::string& p) const;
    void expect_keyword(const std::string& kw);
    void expect_punct(const std::string& p);
    std::string expect_ident();
    
    // Expression parsing
    std::unique_ptr<Expr> parse_or_expr();
    std::unique_ptr<Expr> parse_and_expr();
    std::unique_ptr<Expr> parse_comparison_expr();
    std::unique_ptr<Expr> parse_primary_expr();
    std::unique_ptr<ColumnRef> parse_column_ref();
    Value parse_literal();
    
    // Statement parsing
    std::unique_ptr<Statement> parse_create();
    std::unique_ptr<Statement> parse_create_table();
    std::unique_ptr<Statement> parse_create_index();
    std::unique_ptr<Statement> parse_insert();
    std::unique_ptr<Statement> parse_update();
    std::unique_ptr<Statement> parse_delete();
    std::unique_ptr<Statement> parse_select();
    
    // SELECT helpers
    std::vector<std::variant<std::string, AggExpr>> parse_select_list();
    std::variant<std::string, AggExpr> parse_select_item();
    std::string parse_qualified_ident();
    std::unique_ptr<JoinClause> parse_join();
    
    ColumnDef parse_column_def();
    
public:
    explicit Parser(const std::vector<Token>& toks);
    std::unique_ptr<Statement> parse();
};
