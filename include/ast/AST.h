#ifndef SPECTER_AST_AST_H
#define SPECTER_AST_AST_H

#include <ast/Type.h>
#include <utils/SourceLocation.h>
#include <memory>
#include <utility>
#include <vector>
#include <string>

namespace specter
{
    enum class BinaryOp
    {
        ADD, SUB, MUL, DIV, MOD,
        EQUAL, NOT_EQUAL,
        LESS_THAN, LESS_EQUAL, GREATER_THAN, GREATER_EQUAL,
        LOGICAL_AND, LOGICAL_OR,
        ASSIGN
    };

    enum class UnaryOp
    {
        NEGATE, LOGICAL_NOT
    };

    class ASTNode
    {
    public:
        virtual ~ASTNode() = default;
        SourceLocation location;

    protected:
        explicit ASTNode(SourceLocation  loc) : location(std::move(loc)) {}
    };

    class Expression : public ASTNode
    {
    public:
        std::unique_ptr<Type> type;

    protected:
        explicit Expression(const SourceLocation& loc) : ASTNode(loc) {}
    };

    class Statement : public ASTNode
    {
    protected:
        explicit Statement(const SourceLocation& loc) : ASTNode(loc) {}
    };

    class IntegerLiteral final : public Expression
    {
    public:
        int value;

        IntegerLiteral(const int val, const SourceLocation& loc)
            : Expression(loc)
            , value(val)
        {

        }
    };

    class FloatLiteral final : public Expression
    {
    public:
        double value;

        FloatLiteral(const double val, const SourceLocation& loc)
            : Expression(loc)
            , value(val)
        {

        }
    };

    class BooleanLiteral final : public Expression
    {
    public:
        bool value;

        BooleanLiteral(const bool val, const SourceLocation& loc)
            : Expression(loc)
            , value(val)
        {

        }
    };

    class StringLiteral final : public Expression
    {
    public:
        std::string value;

        StringLiteral(std::string  val, const SourceLocation& loc)
            : Expression(loc)
            , value(std::move(val))
        {

        }
    };

    class VariableRef final : public Expression
    {
    public:
        std::string name;

        VariableRef(std::string  n, const SourceLocation& loc)
            : Expression(loc)
            , name(std::move(n))
        {

        }
    };

    class BinaryExpression final : public Expression
    {
    public:
        BinaryOp op;
        std::unique_ptr<Expression> left;
        std::unique_ptr<Expression> right;

        BinaryExpression(const BinaryOp operation, std::unique_ptr<Expression> l,
                         std::unique_ptr<Expression> r, const SourceLocation& loc)
            : Expression(loc)
            , op(operation)
            , left(std::move(l))
            , right(std::move(r))
        {

        }
    };

    class UnaryExpression final : public Expression
    {
    public:
        UnaryOp op;
        std::unique_ptr<Expression> operand;

        UnaryExpression(const UnaryOp operation, std::unique_ptr<Expression> expr,
                        const SourceLocation& loc)
            : Expression(loc)
            , op(operation)
            , operand(std::move(expr))
        {

        }
    };

    class CallExpression final : public Expression
    {
    public:
        std::string functionName;
        std::vector<std::unique_ptr<Expression>> arguments;

        CallExpression(std::string  name, std::vector<std::unique_ptr<Expression>> args, const SourceLocation& loc)
            : Expression(loc)
            , functionName(std::move(name))
            , arguments(std::move(args))
        {

        }
    };

    class VariableDecl final : public Statement
    {
    public:
        std::unique_ptr<Type> type;
        std::string name;
        std::unique_ptr<Expression> initializer;

        VariableDecl(std::unique_ptr<Type> t, std::string n, std::unique_ptr<Expression> init, const SourceLocation& loc)
            : Statement(loc)
            , type(std::move(t))
            , name(std::move(n))
            , initializer(std::move(init))
        {

        }
    };

    class ExpressionStatement final : public Statement
    {
    public:
        std::unique_ptr<Expression> expression;

        ExpressionStatement(std::unique_ptr<Expression> expr, const SourceLocation& loc)
            : Statement(loc)
            , expression(std::move(expr))
        {

        }
    };

    class BlockStatement final : public Statement
    {
    public:
        std::vector<std::unique_ptr<Statement>> statements;

        BlockStatement(std::vector<std::unique_ptr<Statement>> stmts, const SourceLocation& loc)
            : Statement(loc)
            , statements(std::move(stmts))
        {

        }
    };

    class IfStatement final : public Statement
    {
    public:
        std::unique_ptr<Expression> condition;
        std::unique_ptr<Statement> thenBranch;
        std::unique_ptr<Statement> elseBranch;

        IfStatement(std::unique_ptr<Expression> cond, std::unique_ptr<Statement> thenBr,
                    std::unique_ptr<Statement> elseBr, const SourceLocation& loc)
            : Statement(loc)
            , condition(std::move(cond))
            , thenBranch(std::move(thenBr))
            , elseBranch(std::move(elseBr))
        {

        }
    };

    class WhileStatement final : public Statement
    {
    public:
        std::unique_ptr<Expression> condition;
        std::unique_ptr<Statement> body;

        WhileStatement(std::unique_ptr<Expression> cond, std::unique_ptr<Statement> b,
                       const SourceLocation& loc)
            : Statement(loc)
            , condition(std::move(cond))
            , body(std::move(b))
        {

        }
    };

    class ReturnStatement final : public Statement
    {
    public:
        std::unique_ptr<Expression> value;

        ReturnStatement(std::unique_ptr<Expression> val, const SourceLocation& loc)
            : Statement(loc)
            , value(std::move(val))
        {

        }
    };

    class Parameter
    {
    public:
        std::unique_ptr<Type> type;
        std::string name;

        Parameter(std::unique_ptr<Type> t, std::string  n)
            : type(std::move(t))
            , name(std::move(n))
        {

        }
    };

    class FunctionDecl final : public ASTNode
    {
    public:
        std::unique_ptr<Type> returnType;
        std::string name;
        std::vector<std::unique_ptr<Parameter>> parameters;
        std::unique_ptr<BlockStatement> body;

        FunctionDecl(std::unique_ptr<Type> retType, std::string  n,
                     std::vector<std::unique_ptr<Parameter>> params,
                     std::unique_ptr<BlockStatement> b, const SourceLocation& loc)
            : ASTNode(loc)
            , returnType(std::move(retType))
            , name(std::move(n))
            , parameters(std::move(params))
            , body(std::move(b))
        {

        }
    };

    class Program final : public ASTNode
    {
    public:
        std::vector<std::unique_ptr<FunctionDecl>> functions;

        Program(std::vector<std::unique_ptr<FunctionDecl>> funcs, const SourceLocation& loc)
            : ASTNode(loc)
            , functions(std::move(funcs))
        {

        }
    };
}

#endif
