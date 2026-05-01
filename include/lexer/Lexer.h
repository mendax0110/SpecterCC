#ifndef SPECTER_LEXER_LEXER_H
#define SPECTER_LEXER_LEXER_H

#include <lexer/Token.h>
#include <string>
#include <vector>
#include <memory>

namespace specter
{
    class Lexer
    {
    public:
        explicit Lexer(std::string  source, std::string  filename = "");

        std::vector<Token> tokenize();

        [[nodiscard]] bool hasErrors() const { return hasErrors_; }
        [[nodiscard]] const std::vector<std::string>& getErrors() const { return errors_; }

    private:
        Token nextToken();

        [[nodiscard]] char peek() const;
        [[nodiscard]] char peekNext() const;
        char advance();

        [[nodiscard]] bool isAtEnd() const;
        bool match(char expected);

        void skipWhitespace();
        void skipComment();
        void skipPreprocessor();

        [[nodiscard]] Token makeToken(TokenType type) const;
        [[nodiscard]] Token makeToken(TokenType type, const std::string& lexeme) const;

        Token identifier();
        Token number();
        Token string();
        Token character();

        static TokenType identifierType(const std::string& text);

        void error(const std::string& message);
        Token errorToken(const std::string& message);

        std::string source_;
        std::string filename_;
        size_t current_;
        size_t line_;
        size_t column_;
        size_t tokenStart_;
        size_t tokenStartColumn_;
        bool hasErrors_;
        std::vector<std::string> errors_;
    };
}

#endif
