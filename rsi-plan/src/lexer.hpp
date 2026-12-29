#pragma once

#include <stdexcept>
#include <string>
#include <vector>

namespace autoplan {

enum class TokenType {
    LParen,
    RParen,
    Dash,
    Equals,
    Keyword,
    Variable,
    Number,
    Symbol,
    EndOfFile
};

struct Token {
    TokenType type = TokenType::EndOfFile;
    std::string text;
    int line = 1;
    int col = 1;
};

class ParseError : public std::runtime_error {
public:
    ParseError(const std::string& msg, int line = 0, int col = 0);
    int line() const { return line_; }
    int col() const { return col_; }

private:
    int line_;
    int col_;
};

std::vector<Token> tokenize(const std::string& input, const std::string& filename = "");

} // namespace autoplan
