// SQL lexer - tokenizes SQL statements
#include "lexer.h"
#include <cctype>
#include <algorithm>
#include <stdexcept>

Lexer::Lexer(const std::string& s) : sql(s), pos(0) {
    // Initialize keywords
    const char* kws[] = {
        "SELECT", "FROM", "WHERE", "AND", "OR", "NOT", "IS",
        "ORDER", "BY", "GROUP", "ASC", "DESC", "LIMIT",
        "INSERT", "INTO", "VALUES",
        "UPDATE", "SET", "DELETE",
        "CREATE", "TABLE", "INDEX", "ON",
        "JOIN", "INNER",
        "PRIMARY", "KEY",
        "INT", "INTEGER", "TEXT", "VARCHAR", "REAL", "FLOAT",
        "EXPLAIN", "TRUE", "FALSE", "NULL",
        "BEGIN", "COMMIT", "ROLLBACK", "TRANSACTION",
        "COUNT", "SUM", "AVG", "MIN", "MAX", "DISTINCT", "AS"
    };
    for (const char* kw : kws) {
        keywords.insert(kw);
    }
}

char Lexer::current() const {
    return pos < sql.size() ? sql[pos] : '\0';
}

void Lexer::skip_whitespace() {
    while (pos < sql.size() && std::isspace(sql[pos])) {
        pos++;
    }
}

bool Lexer::is_keyword(const std::string& s) const {
    std::string upper = s;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    return keywords.count(upper) > 0;
}

Token Lexer::read_number() {
    size_t start = pos;
    std::string num;
    
    while (pos < sql.size() && (std::isdigit(sql[pos]) || sql[pos] == '.')) {
        num += sql[pos++];
    }
    
    return Token(TokType::NUMBER, num, start);
}

Token Lexer::read_string() {
    size_t start = pos;
    char quote = sql[pos++];
    std::string value;
    
    while (pos < sql.size() && sql[pos] != quote) {
        if (sql[pos] == '\\' && pos + 1 < sql.size()) {
            pos++;
            value += sql[pos++];
        } else {
            value += sql[pos++];
        }
    }
    
    if (pos < sql.size()) pos++; // Skip closing quote
    
    return Token(TokType::STRING, value, start);
}

Token Lexer::read_identifier() {
    size_t start = pos;
    std::string ident;
    
    while (pos < sql.size() && (std::isalnum(sql[pos]) || sql[pos] == '_')) {
        ident += sql[pos++];
    }
    
    std::string upper = ident;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    
    if (is_keyword(ident)) {
        return Token(TokType::KEYWORD, upper, start, ident);
    }
    
    return Token(TokType::IDENT, ident, start);
}

Token Lexer::read_operator() {
    size_t start = pos;
    std::string op(1, sql[pos++]);
    
    // Check for two-character operators
    if (pos < sql.size()) {
        std::string two_char = op + sql[pos];
        if (two_char == "<=" || two_char == ">=" || two_char == "!=" || two_char == "<>") {
            pos++;
            return Token(TokType::OP, two_char == "<>" ? "!=" : two_char, start);
        }
    }
    
    return Token(TokType::OP, op, start);
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    
    while (pos < sql.size()) {
        skip_whitespace();
        if (pos >= sql.size()) break;
        
        char c = current();
        
        // String literals
        if (c == '\'' || c == '"') {
            tokens.push_back(read_string());
        }
        // Numbers
        else if (std::isdigit(c)) {
            tokens.push_back(read_number());
        }
        // Identifiers and keywords
        else if (std::isalpha(c) || c == '_') {
            tokens.push_back(read_identifier());
        }
        // Operators
        else if (c == '=' || c == '<' || c == '>' || c == '!') {
            tokens.push_back(read_operator());
        }
        // Punctuation
        else if (c == '(' || c == ')' || c == ',' || c == ';' || c == '*' || c == '.') {
            tokens.push_back(Token(TokType::PUNCT, std::string(1, c), pos));
            pos++;
        }
        else {
            throw std::runtime_error(std::string("Unexpected character: ") + c);
        }
    }
    
    tokens.push_back(Token(TokType::END_OF_FILE, "", pos));
    return tokens;
}
