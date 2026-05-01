#include <lexer/Lexer.h>
#include <cctype>
#include <unordered_map>
#include <sstream>
#include <utility>

using namespace specter;

Lexer::Lexer(std::string source, std::string filename)
    : source_(std::move(source))
    , filename_(std::move(filename))
    , current_(0)
    , line_(1)
    , column_(1)
    , tokenStart_(0)
    , tokenStartColumn_(1)
    , hasErrors_(false)
{

}

std::vector<Token> Lexer::tokenize()
{
    std::vector<Token> tokens;
    
    while (!isAtEnd())
    {
        Token token = nextToken();
        tokens.push_back(token);
        if (token.type == TokenType::END_OF_FILE)
        {
            break;
        }
    }
    
    return tokens;
}

Token Lexer::nextToken()
{
    skipWhitespace();
    
    tokenStart_ = current_;
    tokenStartColumn_ = column_;
    
    if (isAtEnd())
    {
        return makeToken(TokenType::END_OF_FILE);
    }
    
    const char c = advance();
    
    if (std::isalpha(c) || c == '_')
    {
        current_--;
        column_--;
        return identifier();
    }
    
    if (std::isdigit(c))
    {
        current_--;
        column_--;
        return number();
    }
    
    switch (c)
    {
        case '(': return makeToken(TokenType::LEFT_PAREN);
        case ')': return makeToken(TokenType::RIGHT_PAREN);
        case '{': return makeToken(TokenType::LEFT_BRACE);
        case '}': return makeToken(TokenType::RIGHT_BRACE);
        case '[': return makeToken(TokenType::LEFT_BRACKET);
        case ']': return makeToken(TokenType::RIGHT_BRACKET);
        case ';': return makeToken(TokenType::SEMICOLON);
        case ',': return makeToken(TokenType::COMMA);
        case '.': return makeToken(TokenType::DOT);
        case ':': return makeToken(TokenType::COLON);
        case '+': return makeToken(TokenType::PLUS);
        case '-': return makeToken(TokenType::MINUS);
        case '*': return makeToken(TokenType::STAR);
        case '%': return makeToken(TokenType::PERCENT);
        case '/':
            if (match('/'))
            {
                skipComment();
                return nextToken();
            }
            return makeToken(TokenType::SLASH);
        case '=':
            return makeToken(match('=') ? TokenType::EQUAL_EQUAL : TokenType::EQUAL);
        case '!':
            return makeToken(match('=') ? TokenType::NOT_EQUAL : TokenType::EXCLAMATION);
        case '<':
            return makeToken(match('=') ? TokenType::LESS_EQUAL : TokenType::LESS_THAN);
        case '>':
            return makeToken(match('=') ? TokenType::GREATER_EQUAL : TokenType::GREATER_THAN);
        case '&':
            return makeToken(match('&') ? TokenType::AMPERSAND_AMPERSAND : TokenType::AMPERSAND);
        case '|':
            return makeToken(match('|') ? TokenType::PIPE_PIPE : TokenType::PIPE);
        case '"':
            return string();
        case '\'':
            return character();
        case '#':
            skipPreprocessor();
            return nextToken();
        default:
            return errorToken(std::string("Unexpected character: '") + c + "'");
    }
}

char Lexer::peek() const
{
    if (isAtEnd()) return '\0';
    return source_[current_];
}

char Lexer::peekNext() const
{
    if (current_ + 1 >= source_.length()) return '\0';
    return source_[current_ + 1];
}

char Lexer::advance()
{
    const char c = source_[current_++];
    if (c == '\n')
    {
        line_++;
        column_ = 1;
    }
    else
    {
        column_++;
    }
    return c;
}

bool Lexer::isAtEnd() const
{
    return current_ >= source_.length();
}

bool Lexer::match(const char expected)
{
    if (isAtEnd() || source_[current_] != expected)
    {
        return false;
    }
    advance();
    return true;
}

void Lexer::skipWhitespace()
{
    while (!isAtEnd())
    {
        const char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        {
            advance();
        }
        else
        {
            break;
        }
    }
}

void Lexer::skipComment()
{
    while (!isAtEnd() && peek() != '\n')
    {
        advance();
    }
}

void Lexer::skipPreprocessor()
{
    while (!isAtEnd() && peek() != '\n')
    {
        advance();
    }
}

Token Lexer::makeToken(const TokenType type) const
{
    const std::string lexeme = source_.substr(tokenStart_, current_ - tokenStart_);
    return {type, lexeme, SourceLocation(filename_, line_, tokenStartColumn_)};
}

Token Lexer::makeToken(const TokenType type, const std::string& lexeme) const
{
    return {type, lexeme, SourceLocation(filename_, line_, tokenStartColumn_)};
}

Token Lexer::identifier()
{
    while (!isAtEnd() && (std::isalnum(peek()) || peek() == '_'))
    {
        advance();
    }
    
    const std::string text = source_.substr(tokenStart_, current_ - tokenStart_);
    const TokenType type = identifierType(text);
    return makeToken(type, text);
}

Token Lexer::number()
{
    bool isFloat = false;
    
    while (!isAtEnd() && std::isdigit(peek()))
    {
        advance();
    }
    
    if (!isAtEnd() && peek() == '.' && std::isdigit(peekNext()))
    {
        isFloat = true;
        advance();
        while (!isAtEnd() && std::isdigit(peek()))
        {
            advance();
        }
    }
    
    const std::string text = source_.substr(tokenStart_, current_ - tokenStart_);
    const TokenType type = isFloat ? TokenType::FLOAT_LITERAL : TokenType::INTEGER_LITERAL;
    return makeToken(type, text);
}

Token Lexer::string()
{
    while (!isAtEnd() && peek() != '"')
    {
        if (peek() == '\\')
        {
            advance();
            if (!isAtEnd()) advance();
        }
        else
        {
            advance();
        }
    }
    
    if (isAtEnd())
    {
        return errorToken("Unterminated string literal");
    }
    
    advance();
    
    const std::string text = source_.substr(tokenStart_, current_ - tokenStart_);
    return makeToken(TokenType::STRING_LITERAL, text);
}

Token Lexer::character()
{
    if (!isAtEnd() && peek() == '\\')
    {
        advance();
        if (isAtEnd())
        {
            return errorToken("Unterminated character literal");
        }
    }
    
    if (!isAtEnd())
    {
        advance();
    }
    else
    {
        return errorToken("Unterminated character literal");
    }
    
    if (!isAtEnd() && peek() == '\'')
    {
        advance();
    }
    else
    {
        return errorToken("Unterminated character literal");
    }
    
    const std::string text = source_.substr(tokenStart_, current_ - tokenStart_);
    return makeToken(TokenType::CHAR_LITERAL, text);
}

TokenType Lexer::identifierType(const std::string& text)
{
    static const std::unordered_map<std::string, TokenType> keywords = {
        {"int", TokenType::KEYWORD_INT},
        {"float", TokenType::KEYWORD_FLOAT},
        {"double", TokenType::KEYWORD_DOUBLE},
        {"char", TokenType::KEYWORD_CHAR},
        {"void", TokenType::KEYWORD_VOID},
        {"bool", TokenType::KEYWORD_BOOL},
        {"if", TokenType::KEYWORD_IF},
        {"else", TokenType::KEYWORD_ELSE},
        {"while", TokenType::KEYWORD_WHILE},
        {"for", TokenType::KEYWORD_FOR},
        {"return", TokenType::KEYWORD_RETURN},
        {"true", TokenType::KEYWORD_TRUE},
        {"false", TokenType::KEYWORD_FALSE}
    };

    const auto it = keywords.find(text);
    if (it != keywords.end())
    {
        return it->second;
    }
    
    return TokenType::IDENTIFIER;
}

void Lexer::error(const std::string& message)
{
    std::stringstream ss;
    ss << filename_ << ":" << line_ << ":" << tokenStartColumn_ << ": error: " << message;
    errors_.push_back(ss.str());
    hasErrors_ = true;
}

Token Lexer::errorToken(const std::string& message)
{
    error(message);
    return makeToken(TokenType::UNKNOWN);
}