
/**************************************************************************/
/*  parser.h                                                              */
/**************************************************************************/

#pragma once

#include "ast.h"
#include "lexer.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace ArabScript {

struct ParserError {
    std::string message;
    std::size_t line;
    std::size_t column;
};

class Parser {
public:
    explicit Parser(const std::vector<Token> &p_tokens);

    std::shared_ptr<ProgramNode> parse();

    const std::vector<ParserError> &get_errors() const;

private:
    std::vector<Token> tokens;
    std::vector<ParserError> errors;

    std::size_t current = 0;

    const Token &peek() const;
    const Token &previous() const;

    bool is_at_end() const;
    bool check(TokenType p_type) const;
    bool match(TokenType p_type);
    bool match_keyword(const std::string &p_keyword);

    const Token &advance();

    void report_error(
            const std::string &p_message,
            const Token &p_token);

    void synchronize();

    StatementPtr parse_statement();
    StatementPtr parse_variable_declaration();
    StatementPtr parse_if_statement();
    StatementPtr parse_expression_statement();

    ExpressionPtr parse_expression();
    ExpressionPtr parse_equality();
    ExpressionPtr parse_comparison();
    ExpressionPtr parse_term();
    ExpressionPtr parse_factor();
    ExpressionPtr parse_unary();
    ExpressionPtr parse_primary();
};

} // namespace ArabScript
