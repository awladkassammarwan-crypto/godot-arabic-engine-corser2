
/**************************************************************************/
/*  parser.cpp                                                            */
/**************************************************************************/

#include "parser.h"

#include <utility>

namespace ArabScript {

Parser::Parser(const std::vector<Token> &p_tokens) {
    tokens = p_tokens;
}

const std::vector<ParserError> &Parser::get_errors() const {
    return errors;
}

const Token &Parser::peek() const {
    static const Token empty_token = {
        TokenType::END_OF_FILE, "", 0, 0
    };

    if (current >= tokens.size()) {
        return empty_token;
    }

    return tokens[current];
}

const Token &Parser::previous() const {
    static const Token empty_token = {
        TokenType::END_OF_FILE, "", 0, 0
    };

    if (current == 0 || current > tokens.size()) {
        return empty_token;
    }

    return tokens[current - 1];
}

bool Parser::is_at_end() const {
    return peek().type == TokenType::END_OF_FILE;
}

bool Parser::check(TokenType p_type) const {
    return peek().type == p_type;
}

const Token &Parser::advance() {
    if (!is_at_end()) {
        current++;
    }

    return previous();
}

bool Parser::match(TokenType p_type) {
    if (!check(p_type)) {
        return false;
    }

    advance();
    return true;
}

bool Parser::match_keyword(const std::string &p_keyword) {
    if (
        peek().type != TokenType::KEYWORD ||
        peek().lexeme != p_keyword
    ) {
        return false;
    }

    advance();
    return true;
}

void Parser::report_error(
        const std::string &p_message,
        const Token &p_token) {
    errors.push_back({
        p_message,
        p_token.line,
        p_token.column
    });
}

void Parser::synchronize() {
    if (!is_at_end()) {
        advance();
    }

    while (!is_at_end()) {
        if (previous().type == TokenType::NEWLINE) {
            return;
        }

        if (check(TokenType::DEDENT)) {
            return;
        }

        if (check(TokenType::KEYWORD)) {
            const std::string &word = peek().lexeme;

            if (
                word == "متغير" ||
                word == "ثابت" ||
                word == "إذا" ||
                word == "دالة" ||
                word == "أرجع"
            ) {
                return;
            }
        }

        advance();
    }
}

std::shared_ptr<ProgramNode> Parser::parse() {
    errors.clear();
    current = 0;

    std::shared_ptr<ProgramNode> program =
            std::make_shared<ProgramNode>();

    while (!is_at_end()) {
        if (match(TokenType::NEWLINE)) {
            continue;
        }

        if (match(TokenType::DEDENT)) {
            continue;
        }

        std::size_t old_position = current;

        StatementPtr statement = parse_statement();

        if (statement) {
            program->statements.push_back(statement);
        }

        if (current == old_position) {
            report_error(
                    "Parser could not advance.",
                    peek()
            );
            advance();
        }

        if (!errors.empty() && !statement) {
            synchronize();
        }
    }

    return program;
}

StatementPtr Parser::parse_statement() {
    if (match_keyword("متغير")) {
        return parse_variable_declaration();
    }

    if (match_keyword("ثابت")) {
        return parse_variable_declaration();
    }

    if (match_keyword("إذا")) {
        return parse_if_statement();
    }

    return parse_expression_statement();
}

StatementPtr Parser::parse_variable_declaration() {
    if (!check(TokenType::IDENTIFIER)) {
        report_error(
                "Expected variable name.",
                peek()
        );
        return nullptr;
    }

    std::string name = advance().lexeme;

    if (
        !check(TokenType::OPERATOR) ||
        peek().lexeme != "="
    ) {
        report_error(
                "Expected '=' after variable name.",
                peek()
        );
        return nullptr;
    }

    advance();

    ExpressionPtr initializer = parse_expression();

    if (!initializer) {
        return nullptr;
    }

    match(TokenType::NEWLINE);

    return std::make_shared<VariableDeclaration>(
            name,
            initializer
    );
}

StatementPtr Parser::parse_if_statement() {
    ExpressionPtr condition = parse_expression();

    if (!condition) {
        return nullptr;
    }

    if (!match(TokenType::COLON)) {
        report_error(
                "Expected ':' after condition.",
                peek()
        );
        return nullptr;
    }

    match(TokenType::NEWLINE);

    if (!match(TokenType::INDENT)) {
        report_error(
                "Expected indented block after if.",
                peek()
        );
        return nullptr;
    }

    std::shared_ptr<IfStatement> statement =
            std::make_shared<IfStatement>(condition);

    while (
        !is_at_end() &&
        !check(TokenType::DEDENT)
    ) {
        if (match(TokenType::NEWLINE)) {
            continue;
        }

        StatementPtr child = parse_statement();

        if (child) {
            statement->body.push_back(child);
        } else {
            synchronize();
        }
    }

    match(TokenType::DEDENT);

    if (match_keyword("وإلا")) {
        if (!match(TokenType::COLON)) {
            report_error(
                    "Expected ':' after وإلا.",
                    peek()
            );
            return statement;
        }

        match(TokenType::NEWLINE);

        if (!match(TokenType::INDENT)) {
            report_error(
                    "Expected indented block after وإلا.",
                    peek()
            );
            return statement;
        }

        while (
            !is_at_end() &&
            !check(TokenType::DEDENT)
        ) {
            if (match(TokenType::NEWLINE)) {
                continue;
            }

            StatementPtr child = parse_statement();

            if (child) {
                statement->else_body.push_back(child);
            } else {
                synchronize();
            }
        }

        match(TokenType::DEDENT);
    }

    return statement;
}

StatementPtr Parser::parse_expression_statement() {
    ExpressionPtr expression = parse_expression();

    if (!expression) {
        return nullptr;
    }

    match(TokenType::NEWLINE);

    return std::make_shared<ExpressionStatement>(
            expression
    );
}

ExpressionPtr Parser::parse_expression() {
    return parse_equality();
}

ExpressionPtr Parser::parse_equality() {
    ExpressionPtr expression = parse_comparison();

    while (
        check(TokenType::OPERATOR) &&
        (
            peek().lexeme == "==" ||
            peek().lexeme == "!="
        )
    ) {
        std::string op = advance().lexeme;
        ExpressionPtr right = parse_comparison();

        if (!right) {
            return nullptr;
        }

        expression = std::make_shared<BinaryExpression>(
                expression,
                op,
                right
        );
    }

    return expression;
}

ExpressionPtr Parser::parse_comparison() {
    ExpressionPtr expression = parse_term();

    while (
        check(TokenType::OPERATOR) &&
        (
            peek().lexeme == ">" ||
            peek().lexeme == "<" ||
            peek().lexeme == ">=" ||
            peek().lexeme == "<="
        )
    ) {
        std::string op = advance().lexeme;
        ExpressionPtr right = parse_term();

        if (!right) {
            return nullptr;
        }

        expression = std::make_shared<BinaryExpression>(
                expression,
                op,
                right
        );
    }

    return expression;
}

ExpressionPtr Parser::parse_term() {
    ExpressionPtr expression = parse_factor();

    while (
        check(TokenType::OPERATOR) &&
        (
            peek().lexeme == "+" ||
            peek().lexeme == "-"
        )
    ) {
        std::string op = advance().lexeme;
        ExpressionPtr right = parse_factor();

        if (!right) {
            return nullptr;
        }

        expression = std::make_shared<BinaryExpression>(
                expression,
                op,
                right
        );
    }

    return expression;
}

ExpressionPtr Parser::parse_factor() {
    ExpressionPtr expression = parse_unary();

    while (
        check(TokenType::OPERATOR) &&
        (
            peek().lexeme == "*" ||
            peek().lexeme == "/"
        )
    ) {
        std::string op = advance().lexeme;
        ExpressionPtr right = parse_unary();

        if (!right) {
            return nullptr;
        }

        expression = std::make_shared<BinaryExpression>(
                expression,
                op,
                right
        );
    }

    return expression;
}

ExpressionPtr Parser::parse_unary() {
    if (
        check(TokenType::OPERATOR) &&
        (
            peek().lexeme == "!" ||
            peek().lexeme == "-"
        )
    ) {
        std::string op = advance().lexeme;
        ExpressionPtr right = parse_unary();

        if (!right) {
            return nullptr;
        }

        report_error(
                "Unary expressions are not implemented yet.",
                previous()
        );

        return nullptr;
    }

    return parse_primary();
}

ExpressionPtr Parser::parse_primary() {
    if (
        match(TokenType::INTEGER) ||
        match(TokenType::FLOAT) ||
        match(TokenType::STRING)
    ) {
        return std::make_shared<LiteralExpression>(
                previous().lexeme
        );
    }

    if (match_keyword("صحيح")) {
        return std::make_shared<LiteralExpression>("true");
    }

    if (match_keyword("خطأ")) {
        return std::make_shared<LiteralExpression>("false");
    }

    if (match_keyword("فارغ")) {
        return std::make_shared<LiteralExpression>("null");
    }

    if (match(TokenType::IDENTIFIER)) {
        return std::make_shared<IdentifierExpression>(
                previous().lexeme
        );
    }

    if (match(TokenType::LEFT_PAREN)) {
        ExpressionPtr expression = parse_expression();

        if (!match(TokenType::RIGHT_PAREN)) {
            report_error(
                    "Expected ')' after expression.",
                    peek()
            );
            return nullptr;
        }

        return expression;
    }

    report_error(
            "Expected expression.",
            peek()
    );

    return nullptr;
}

} // namespace ArabScript
