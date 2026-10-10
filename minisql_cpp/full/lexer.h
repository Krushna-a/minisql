#pragma once
#include <string>
#include <vector>
#include <set>

enum class TokType {
    KEYWORD, IDENT, NUMBER, STRING, OP, PUNCT, END_OF_FILE
};

struct Token {
    TokType type;
    std::string value;
    size_t pos;
    std::string text;
    
    Token(TokType t, const std::string& v, size_t p, const std::string& txt = "")
        : type(t), value(v), pos(p), text(txt.empty() ? v : txt) {}
};

class Lexer {
private:
    std::string sql;
    size_t pos;
    std::set<std::string> keywords;
    
    char current() const;
    void skip_whitespace();
    bool is_keyword(const std::string& s) const;
    Token read_number();
    Token read_string();
    Token read_identifier();
    Token read_operator();
    
public:
    explicit Lexer(const std::string& sql);
    std::vector<Token> tokenize();
};
