#include "lexer.hpp"

#include <cctype>
#include <sstream>

namespace autoplan {

namespace {

std::string format_error(const std::string& msg, int line, int col) {
    if (line <= 0) return msg;
    std::ostringstream oss;
    oss << "line " << line << ":" << col << ": " << msg;
    return oss.str();
}

bool is_delim(char c) {
    return c == '(' || c == ')' || c == ';' || std::isspace(static_cast<unsigned char>(c));
}

bool is_number_token(const std::string& s) {
    if (s.empty()) return false;
    size_t i = 0;
    if (s[i] == '-') {
        if (s.size() == 1) return false;
        i++;
    }
    bool has_digit = false;
    bool has_dot = false;
    for (; i < s.size(); ++i) {
        char c = s[i];
        if (std::isdigit(static_cast<unsigned char>(c))) {
            has_digit = true;
        } else if (c == '.' && !has_dot) {
            has_dot = true;
        } else {
            return false;
        }
    }
    return has_digit;
}

} // namespace

ParseError::ParseError(const std::string& msg, int line, int col)
    : std::runtime_error(format_error(msg, line, col)), line_(line), col_(col) {}

std::vector<Token> tokenize(const std::string& input, const std::string& filename) {
    std::vector<Token> tokens;
    tokens.reserve(input.size() / 4 + 16);

    int line = 1;
    int col = 1;
    size_t n = input.size();
    size_t i = 0;

    while (i < n) {
        char c = input[i];

        if (std::isspace(static_cast<unsigned char>(c))) {
            if (c == '\n') {
                line++;
                col = 1;
            } else {
                col++;
            }
            i++;
            continue;
        }

        if (c == ';') {
            while (i < n && input[i] != '\n') {
                i++;
            }
            continue;
        }

        if (c == '(') {
            tokens.push_back(Token{TokenType::LParen, "(", line, col});
            i++;
            col++;
            continue;
        }

        if (c == ')') {
            tokens.push_back(Token{TokenType::RParen, ")", line, col});
            i++;
            col++;
            continue;
        }

        if (c == '"') {
            int start_line = line;
            int start_col = col;
            i++;
            col++;
            std::string text;
            bool closed = false;
            while (i < n) {
                if (input[i] == '"' ) {
                    i++;
                    col++;
                    closed = true;
                    break;
                }
                if (input[i] == '\n') {
                    line++;
                    col = 1;
                } else {
                    col++;
                }
                text.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(input[i]))));
                i++;
            }
            if (!closed) {
                throw ParseError((filename.empty() ? "" : filename + ": ") + "unterminated string literal", start_line, start_col);
            }
            tokens.push_back(Token{TokenType::Symbol, std::move(text), start_line, start_col});
            continue;
        }

        int start_line = line;
        int start_col = col;
        std::string text;
        text.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(input[i]))));
        i++;
        col++;
        while (i < n && !is_delim(input[i]) && input[i] != '?') {
            text.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(input[i]))));
            i++;
            col++;
        }

        if (text == "-") {
            tokens.push_back(Token{TokenType::Dash, "-", start_line, start_col});
        } else if (text == "=") {
            tokens.push_back(Token{TokenType::Equals, "=", start_line, start_col});
        } else if (text[0] == ':') {
            if (text.size() == 1) {
                throw ParseError((filename.empty() ? "" : filename + ": ") + "bare ':' token", start_line, start_col);
            }
            tokens.push_back(Token{TokenType::Keyword, std::move(text), start_line, start_col});
        } else if (text[0] == '?') {
            if (text.size() == 1) {
                throw ParseError((filename.empty() ? "" : filename + ": ") + "bare '?' variable", start_line, start_col);
            }
            tokens.push_back(Token{TokenType::Variable, std::move(text), start_line, start_col});
        } else if (is_number_token(text)) {
            tokens.push_back(Token{TokenType::Number, std::move(text), start_line, start_col});
        } else {
            tokens.push_back(Token{TokenType::Symbol, std::move(text), start_line, start_col});
        }
    }

    tokens.push_back(Token{TokenType::EndOfFile, "", line, col});
    return tokens;
}

} // namespace autoplan
