#ifndef SPECTER_PARSER_PARSER_H
#define SPECTER_PARSER_PARSER_H

#include <lexer/Token.h>
#include <ast/AST.h>
#include <vector>
#include <memory>
#include <string>

namespace specter
{
    class Parser
    {
    public:
        explicit Parser(const std::vector<Token>& tokens);

        std::unique_ptr<Program> parse();

        [[nodiscard]] bool hasErrors() const { return hasErrors_; }
        [[nodiscard]] const std::vector<std::string>& getErrors() const { return errors_; }

    private:
        std::unique_ptr<FunctionDecl> parseFunctionDecl();
        std::unique_ptr<Statement> parseStatement();
        std::unique_ptr<BlockStatement> parseBlock();
        std::unique_ptr<Statement> parseVariableDecl();
        std::unique_ptr<Statement> parseIfStatement();
        std::unique_ptr<Statement> parseWhileStatement();
        std::unique_ptr<Statement> parseReturnStatement();
        std::unique_ptr<Statement> parseExpressionStatement();

        std::unique_ptr<Expression> parseExpression();
        std::unique_ptr<Expression> parseLogicalOr();
        std::unique_ptr<Expression> parseLogicalAnd();
        std::unique_ptr<Expression> parseEquality();
        std::unique_ptr<Expression> parseRelational();
        std::unique_ptr<Expression> parseAdditive();
        std::unique_ptr<Expression> parseMultiplicative();
        std::unique_ptr<Expression> parseUnary();
        std::unique_ptr<Expression> parsePrimary();
        std::unique_ptr<Expression> parseCallExpression(const std::unique_ptr<Expression> &callee);

        std::unique_ptr<Type> parseType();

        [[nodiscard]] const Token& peek() const;
        [[nodiscard]] const Token& peekNext() const;
        [[nodiscard]] const Token& previous() const;
        [[nodiscard]] bool isAtEnd() const;
        const Token& advance();
        [[nodiscard]] bool check(TokenType type) const;
        bool match(TokenType type);
        bool match(const std::vector<TokenType>& types);
        const Token& consume(TokenType type, const std::string& message);

        void error(const std::string& message);
        void synchronize();

        std::vector<Token> tokens_;
        size_t current_;
        bool hasErrors_;
        std::vector<std::string> errors_;
    };
}

#endif
