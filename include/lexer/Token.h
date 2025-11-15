#ifndef SPECTER_LEXER_TOKEN_H
#define SPECTER_LEXER_TOKEN_H

#include <string>
#include <utils/SourceLocation.h>

namespace specter
{
    enum class TokenType
    {
        END_OF_FILE,

        IDENTIFIER,
        INTEGER_LITERAL,
        FLOAT_LITERAL,
        STRING_LITERAL,
        CHAR_LITERAL,

        KEYWORD_INT,
        KEYWORD_FLOAT,
        KEYWORD_DOUBLE,
        KEYWORD_CHAR,
        KEYWORD_VOID,
        KEYWORD_BOOL,
        KEYWORD_IF,
        KEYWORD_ELSE,
        KEYWORD_WHILE,
        KEYWORD_FOR,
        KEYWORD_RETURN,
        KEYWORD_TRUE,
        KEYWORD_FALSE,

        PLUS,
        MINUS,
        STAR,
        SLASH,
        PERCENT,

        EQUAL,
        EQUAL_EQUAL,
        NOT_EQUAL,
        LESS_THAN,
        LESS_EQUAL,
        GREATER_THAN,
        GREATER_EQUAL,

        AMPERSAND,
        AMPERSAND_AMPERSAND,
        PIPE,
        PIPE_PIPE,
        EXCLAMATION,

        LEFT_PAREN,
        RIGHT_PAREN,
        LEFT_BRACE,
        RIGHT_BRACE,
        LEFT_BRACKET,
        RIGHT_BRACKET,

        SEMICOLON,
        COMMA,
        DOT,
        COLON,

        UNKNOWN
    };

    struct Token
    {
        TokenType type;
        std::string lexeme;
        SourceLocation location;

        Token(const TokenType t, const std::string& lex, const SourceLocation& loc)
            : type(t)
            , lexeme(lex)
            , location(loc)
        {

        }
    };
}

#endif
