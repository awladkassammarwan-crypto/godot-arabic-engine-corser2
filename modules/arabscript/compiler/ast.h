
/**************************************************************************/
/*  ast.h                                                                 */
/**************************************************************************/

#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace ArabScript {

enum class ASTNodeType {
    PROGRAM,
    VARIABLE_DECLARATION,
    CONSTANT_DECLARATION,
    FUNCTION_DECLARATION,
    IF_STATEMENT,
    ELSE_STATEMENT,
    WHILE_STATEMENT,
    FOR_STATEMENT,
    RETURN_STATEMENT,
    EXPRESSION_STATEMENT,

    BINARY_EXPRESSION,
    UNARY_EXPRESSION,
    LITERAL_EXPRESSION,
    IDENTIFIER_EXPRESSION,
    CALL_EXPRESSION,
    ASSIGNMENT_EXPRESSION
};

class ASTNode {
public:
    ASTNodeType type;

    explicit ASTNode(ASTNodeType p_type) :
            type(p_type) {}

    virtual ~ASTNode() = default;
};

using ASTNodePtr = std::shared_ptr<ASTNode>;

class Expression : public ASTNode {
public:
    explicit Expression(ASTNodeType p_type) :
            ASTNode(p_type) {}
};

using ExpressionPtr = std::shared_ptr<Expression>;

class Statement : public ASTNode {
public:
    explicit Statement(ASTNodeType p_type) :
            ASTNode(p_type) {}
};

using StatementPtr = std::shared_ptr<Statement>;

class ProgramNode : public ASTNode {
public:
    std::vector<StatementPtr> statements;

    ProgramNode() :
            ASTNode(ASTNodeType::PROGRAM) {}
};

class LiteralExpression : public Expression {
public:
    std::string value;

    explicit LiteralExpression(const std::string &p_value) :
            Expression(ASTNodeType::LITERAL_EXPRESSION),
            value(p_value) {}
};

class IdentifierExpression : public Expression {
public:
    std::string name;

    explicit IdentifierExpression(const std::string &p_name) :
            Expression(ASTNodeType::IDENTIFIER_EXPRESSION),
            name(p_name) {}
};

class BinaryExpression : public Expression {
public:
    ExpressionPtr left;
    std::string op;
    ExpressionPtr right;

    BinaryExpression(
            ExpressionPtr p_left,
            const std::string &p_op,
            ExpressionPtr p_right) :
            Expression(ASTNodeType::BINARY_EXPRESSION),
            left(std::move(p_left)),
            op(p_op),
            right(std::move(p_right)) {}
};

class VariableDeclaration : public Statement {
public:
    std::string name;
    ExpressionPtr initializer;

    VariableDeclaration(
            const std::string &p_name,
            ExpressionPtr p_initializer) :
            Statement(ASTNodeType::VARIABLE_DECLARATION),
            name(p_name),
            initializer(std::move(p_initializer)) {}
};

class ExpressionStatement : public Statement {
public:
    ExpressionPtr expression;

    explicit ExpressionStatement(ExpressionPtr p_expression) :
            Statement(ASTNodeType::EXPRESSION_STATEMENT),
            expression(std::move(p_expression)) {}
};

class IfStatement : public Statement {
public:
    ExpressionPtr condition;
    std::vector<StatementPtr> body;
    std::vector<StatementPtr> else_body;

    explicit IfStatement(ExpressionPtr p_condition) :
            Statement(ASTNodeType::IF_STATEMENT),
            condition(std::move(p_condition)) {}
};

} // namespace ArabScript
