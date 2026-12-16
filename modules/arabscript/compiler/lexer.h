#pragma once
#ifndef ARABSCRIPT_LEXER_H
#define ARABSCRIPT_LEXER_H

#include <cstddef>
#include <string>
#include <vector>

namespace ArabScript {

enum class TokenType {
    KEYWORD,
    IDENTIFIER,
    INTEGER,
    FLOAT,
    STRING,

    OPERATOR,

    COLON,
    COMMA,
    LEFT_PAREN,
    RIGHT_PAREN,

    NEWLINE,
    INDENT,
    DEDENT,

    END_OF_FILE,
    INVALID
};

struct Token {
    TokenType type;
    std::string lexeme;
    std::size_t line;
    std::size_t column;
};

struct LexerError {
    std::string message;
    std::size_t line;
    std::size_t column;
};

class Lexer {
public:
    explicit Lexer(const std::string &p_source);

    std::vector<Token> tokenize();

    const std::vector<LexerError> &get_errors() const;

private:
    std::string source;

    std::vector<Token> tokens;
    std::vector<LexerError> errors;

    std::vector<std::size_t> indentation_stack;

    std::size_t position = 0;
    std::size_t line = 1;
    std::size_t column = 1;

    bool at_line_start = true;

    char current_char() const;
    char peek(std::size_t p_offset = 1) const;

    bool is_at_end() const;
    void advance();

    void add_token(
        TokenType p_type,
        const std::string &p_lexeme,
        std::size_t p_line,
        std::size_t p_column
    );

    void add_error(
        const std::string &p_message,
        std::size_t p_line,
        std::size_t p_column
    );

    void scan_token();
    void scan_identifier();
    void scan_number();
    void scan_string();
    void scan_operator();

    void handle_indentation();
    void skip_comment();

    bool is_identifier_start(char p_char) const;
    bool is_identifier_part(char p_char) const;
    bool is_digit(char p_char) const;
    bool is_keyword(const std::string &p_text) const;

    void finish();
};

} // namespace ArabScript

#endif
