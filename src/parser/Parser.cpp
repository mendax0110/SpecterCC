#include <parser/Parser.h>
#include <sstream>

using namespace specter;

Parser::Parser(const std::vector<Token>& tokens)
    : tokens_(tokens)
    , current_(0)
    , hasErrors_(false)
{

}

std::unique_ptr<Program> Parser::parse()
{
    std::vector<std::unique_ptr<FunctionDecl>> functions;
    
    while (!isAtEnd())
    {
        try
        {
            auto func = parseFunctionDecl();
            if (func)
                {
                functions.push_back(std::move(func));
            }
        }
        catch (...)
        {
            synchronize();
        }
    }
    
    return std::make_unique<Program>(std::move(functions), SourceLocation());
}

std::unique_ptr<FunctionDecl> Parser::parseFunctionDecl()
{
    auto returnType = parseType();
    if (!returnType)
    {
        error("Invalid return type");
        throw std::runtime_error("Invalid return type");
    }
    
    const Token& name = consume(TokenType::IDENTIFIER, "Expected function name");
    
    consume(TokenType::LEFT_PAREN, "Expected '(' after function name");
    
    std::vector<std::unique_ptr<Parameter>> params;
    if (!check(TokenType::RIGHT_PAREN))
    {
        do
        {
            auto paramType = parseType();
            if (!paramType)
            {
                error("Invalid parameter type");
                throw std::runtime_error("Invalid parameter type");
            }
            const Token& paramName = consume(TokenType::IDENTIFIER, "Expected parameter name");
            params.push_back(std::make_unique<Parameter>(std::move(paramType), paramName.lexeme));
        }while (match(TokenType::COMMA));
    }
    
    consume(TokenType::RIGHT_PAREN, "Expected ')' after parameters");
    
    auto body = parseBlock();
    if (!body)
    {
        error("Invalid function body");
        throw std::runtime_error("Invalid function body");
    }
    
    return std::make_unique<FunctionDecl>(std::move(returnType), name.lexeme, std::move(params), std::move(body), name.location);
}

std::unique_ptr<Statement> Parser::parseStatement()
{
    if (match(TokenType::LEFT_BRACE))
    {
        current_--;
        return parseBlock();
    }
    
    if (match(TokenType::KEYWORD_IF))
    {
        return parseIfStatement();
    }
    
    if (match(TokenType::KEYWORD_WHILE))
    {
        return parseWhileStatement();
    }
    
    if (match(TokenType::KEYWORD_RETURN))
    {
        return parseReturnStatement();
    }
    
    if (check(TokenType::KEYWORD_INT) || check(TokenType::KEYWORD_FLOAT) ||
        check(TokenType::KEYWORD_DOUBLE) || check(TokenType::KEYWORD_CHAR) ||
        check(TokenType::KEYWORD_BOOL) || check(TokenType::KEYWORD_VOID))
    {
        return parseVariableDecl();
    }
    
    return parseExpressionStatement();
}

std::unique_ptr<BlockStatement> Parser::parseBlock()
{
    consume(TokenType::LEFT_BRACE, "Expected '{'");
    
    std::vector<std::unique_ptr<Statement>> statements;
    
    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd())
    {
        statements.push_back(parseStatement());
    }
    
    consume(TokenType::RIGHT_BRACE, "Expected '}'");
    
    return std::make_unique<BlockStatement>(std::move(statements), previous().location);
}

std::unique_ptr<Statement> Parser::parseVariableDecl()
{
    auto type = parseType();
    if (!type)
    {
        error("Invalid variable type");
        throw std::runtime_error("Invalid variable type");
    }
    
    const Token& name = consume(TokenType::IDENTIFIER, "Expected variable name");
    
    std::unique_ptr<Expression> initializer;
    if (match(TokenType::EQUAL))
    {
        initializer = parseExpression();
        if (!initializer)
        {
            error("Invalid initializer expression");
            throw std::runtime_error("Invalid initializer expression");
        }
    }
    
    consume(TokenType::SEMICOLON, "Expected ';' after variable declaration");
    
    return std::make_unique<VariableDecl>(std::move(type), name.lexeme, std::move(initializer), name.location);
}

std::unique_ptr<Statement> Parser::parseIfStatement()
{
    consume(TokenType::LEFT_PAREN, "Expected '(' after 'if'");
    auto condition = parseExpression();
    if (!condition)
    {
        error("Invalid condition expression");
        throw std::runtime_error("Invalid condition expression");
    }
    consume(TokenType::RIGHT_PAREN, "Expected ')' after condition");
    
    auto thenBranch = parseStatement();
    if (!thenBranch)
    {
        error("Invalid then branch");
        throw std::runtime_error("Invalid then branch");
    }
    
    std::unique_ptr<Statement> elseBranch;
    if (match(TokenType::KEYWORD_ELSE))
    {
        elseBranch = parseStatement();
        if (!elseBranch)
        {
            error("Invalid else branch");
            throw std::runtime_error("Invalid else branch");
        }
    }
    
    return std::make_unique<IfStatement>(std::move(condition), std::move(thenBranch), std::move(elseBranch), previous().location);
}

std::unique_ptr<Statement> Parser::parseWhileStatement()
{
    consume(TokenType::LEFT_PAREN, "Expected '(' after 'while'");
    auto condition = parseExpression();
    if (!condition)
    {
        error("Invalid condition expression");
        throw std::runtime_error("Invalid condition expression");
    }
    consume(TokenType::RIGHT_PAREN, "Expected ')' after condition");
    
    auto body = parseStatement();
    if (!body)
    {
        error("Invalid while body");
        throw std::runtime_error("Invalid while body");
    }
    
    return std::make_unique<WhileStatement>(std::move(condition), std::move(body), previous().location);
}

std::unique_ptr<Statement> Parser::parseReturnStatement()
{
    SourceLocation loc = previous().location;
    
    std::unique_ptr<Expression> value;
    if (!check(TokenType::SEMICOLON))
    {
        value = parseExpression();
        if (!value)
        {
            error("Invalid return expression");
            throw std::runtime_error("Invalid return expression");
        }
    }
    
    consume(TokenType::SEMICOLON, "Expected ';' after return statement");
    
    return std::make_unique<ReturnStatement>(std::move(value), loc);
}

std::unique_ptr<Statement> Parser::parseExpressionStatement()
{
    auto expr = parseExpression();
    if (!expr)
    {
        error("Invalid expression");
        throw std::runtime_error("Invalid expression");
    }
    consume(TokenType::SEMICOLON, "Expected ';' after expression");
    return std::make_unique<ExpressionStatement>(std::move(expr), previous().location);
}

std::unique_ptr<Expression> Parser::parseExpression()
{
    auto expr = parseLogicalOr();
    
    if (match(TokenType::EQUAL))
    {
        auto value = parseExpression();
        expr = std::make_unique<BinaryExpression>(BinaryOp::ASSIGN, std::move(expr), std::move(value), previous().location);
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::parseLogicalOr()
{
    auto expr = parseLogicalAnd();
    
    while (match(TokenType::PIPE_PIPE))
    {
        auto right = parseLogicalAnd();
        expr = std::make_unique<BinaryExpression>(BinaryOp::LOGICAL_OR, std::move(expr), std::move(right), previous().location);
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::parseLogicalAnd()
{
    auto expr = parseEquality();
    
    while (match(TokenType::AMPERSAND_AMPERSAND))
    {
        auto right = parseEquality();
        expr = std::make_unique<BinaryExpression>(BinaryOp::LOGICAL_AND, std::move(expr), std::move(right), previous().location);
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::parseEquality()
{
    auto expr = parseRelational();
    
    while (true)
    {
        if (match(TokenType::EQUAL_EQUAL))
        {
            auto right = parseRelational();
            expr = std::make_unique<BinaryExpression>(BinaryOp::EQUAL, std::move(expr), std::move(right), previous().location);
        }
        else if (match(TokenType::NOT_EQUAL))
        {
            auto right = parseRelational();
            expr = std::make_unique<BinaryExpression>(BinaryOp::NOT_EQUAL, std::move(expr), std::move(right), previous().location);
        }
        else
        {
            break;
        }
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::parseRelational()
{
    auto expr = parseAdditive();
    
    while (true)
    {
        if (match(TokenType::LESS_THAN))
        {
            auto right = parseAdditive();
            expr = std::make_unique<BinaryExpression>(BinaryOp::LESS_THAN, std::move(expr), std::move(right), previous().location);
        }
        else if (match(TokenType::LESS_EQUAL))
        {
            auto right = parseAdditive();
            expr = std::make_unique<BinaryExpression>(BinaryOp::LESS_EQUAL, std::move(expr), std::move(right), previous().location);
        }
        else if (match(TokenType::GREATER_THAN))
        {
            auto right = parseAdditive();
            expr = std::make_unique<BinaryExpression>(BinaryOp::GREATER_THAN, std::move(expr), std::move(right), previous().location);
        }
        else if (match(TokenType::GREATER_EQUAL))
        {
            auto right = parseAdditive();
            expr = std::make_unique<BinaryExpression>(BinaryOp::GREATER_EQUAL, std::move(expr), std::move(right), previous().location);
        }
        else
        {
            break;
        }
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::parseAdditive()
{
    auto expr = parseMultiplicative();
    
    while (true)
    {
        if (match(TokenType::PLUS))
        {
            auto right = parseMultiplicative();
            expr = std::make_unique<BinaryExpression>(BinaryOp::ADD, std::move(expr), std::move(right), previous().location);
        }
        else if (match(TokenType::MINUS))
        {
            auto right = parseMultiplicative();
            expr = std::make_unique<BinaryExpression>(BinaryOp::SUB, std::move(expr), std::move(right), previous().location);
        }
        else
        {
            break;
        }
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::parseMultiplicative()
{
    auto expr = parseUnary();
    
    while (true)
    {
        if (match(TokenType::STAR))
        {
            auto right = parseUnary();
            expr = std::make_unique<BinaryExpression>(BinaryOp::MUL, std::move(expr), std::move(right), previous().location);
        }
        else if (match(TokenType::SLASH))
        {
            auto right = parseUnary();
            expr = std::make_unique<BinaryExpression>(BinaryOp::DIV, std::move(expr), std::move(right), previous().location);
        }
        else if (match(TokenType::PERCENT))
        {
            auto right = parseUnary();
            expr = std::make_unique<BinaryExpression>(BinaryOp::MOD, std::move(expr), std::move(right), previous().location);
        }
        else
        {
            break;
        }
    }
    
    return expr;
}

std::unique_ptr<Expression> Parser::parseUnary()
{
    if (match(TokenType::MINUS))
    {
        auto operand = parseUnary();
        return std::make_unique<UnaryExpression>(UnaryOp::NEGATE, std::move(operand), previous().location);
    }
    
    if (match(TokenType::EXCLAMATION))
    {
        auto operand = parseUnary();
        return std::make_unique<UnaryExpression>(UnaryOp::LOGICAL_NOT, std::move(operand), previous().location);
    }
    
    return parsePrimary();
}

std::unique_ptr<Expression> Parser::parsePrimary()
{
    if (match(TokenType::INTEGER_LITERAL))
    {
        int value = std::stoi(previous().lexeme);
        return std::make_unique<IntegerLiteral>(value, previous().location);
    }
    
    if (match(TokenType::FLOAT_LITERAL))
    {
        double value = std::stod(previous().lexeme);
        return std::make_unique<FloatLiteral>(value, previous().location);
    }
    
    if (match(TokenType::KEYWORD_TRUE))
    {
        return std::make_unique<BooleanLiteral>(true, previous().location);
    }
    
    if (match(TokenType::KEYWORD_FALSE))
    {
        return std::make_unique<BooleanLiteral>(false, previous().location);
    }
    
    if (match(TokenType::STRING_LITERAL))
    {
        std::string value = previous().lexeme;
        return std::make_unique<StringLiteral>(value, previous().location);
    }
    
    if (match(TokenType::IDENTIFIER))
    {
        std::string name = previous().lexeme;
        SourceLocation loc = previous().location;
        
        if (match(TokenType::LEFT_PAREN))
        {
            std::vector<std::unique_ptr<Expression>> args;
            
            if (!check(TokenType::RIGHT_PAREN))
            {
                do
                {
                    args.push_back(parseExpression());
                } while (match(TokenType::COMMA));
            }
            
            consume(TokenType::RIGHT_PAREN, "Expected ')' after arguments");
            return std::make_unique<CallExpression>(name, std::move(args), loc);
        }
        
        return std::make_unique<VariableRef>(name, loc);
    }
    
    if (match(TokenType::LEFT_PAREN))
    {
        auto expr = parseExpression();
        consume(TokenType::RIGHT_PAREN, "Expected ')' after expression");
        return expr;
    }
    
    error("Expected expression");
    return nullptr;
}

std::unique_ptr<Expression> Parser::parseCallExpression(const std::unique_ptr<Expression> &callee)
{
    if (!match(TokenType::LEFT_PAREN))
    {
        error("Expected '(' after function name");
        return nullptr;
    }

    if (!dynamic_cast<VariableRef*>(callee.get()))
    {
        error("Invalid function call target");
        return nullptr;
    }

    auto funcRef = static_cast<VariableRef*>(callee.get());
    std::string funcName = funcRef->name.c_str();
    SourceLocation loc = callee->location;
    std::vector<std::unique_ptr<Expression>> args;
    if (!check(TokenType::RIGHT_PAREN))
    {
        do
        {
            args.push_back(parseExpression());
        } while (match(TokenType::COMMA));
    }
    consume(TokenType::RIGHT_PAREN, "Expected ')' after arguments");
    return std::make_unique<CallExpression>(funcName, std::move(args), loc);
}

std::unique_ptr<Type> Parser::parseType()
{
    if (match(TokenType::KEYWORD_INT))
    {
        return std::make_unique<BasicTypeNode>(BasicType::INT);
    }
    if (match(TokenType::KEYWORD_FLOAT))
    {
        return std::make_unique<BasicTypeNode>(BasicType::FLOAT);
    }
    if (match(TokenType::KEYWORD_DOUBLE))
    {
        return std::make_unique<BasicTypeNode>(BasicType::DOUBLE);
    }
    if (match(TokenType::KEYWORD_CHAR))
    {
        return std::make_unique<BasicTypeNode>(BasicType::CHAR);
    }
    if (match(TokenType::KEYWORD_BOOL))
    {
        return std::make_unique<BasicTypeNode>(BasicType::BOOL);
    }
    if (match(TokenType::KEYWORD_VOID))
    {
        return std::make_unique<BasicTypeNode>(BasicType::VOID);
    }
    
    error("Expected type");
    return nullptr;
}

const Token& Parser::peek() const
{
    return tokens_[current_];
}

const Token& Parser::peekNext() const
{
    if (current_ + 1 < tokens_.size())
    {
        return tokens_[current_ + 1];
    }
    return tokens_[current_];
}

const Token& Parser::previous() const
{
    return tokens_[current_ - 1];
}

bool Parser::isAtEnd() const
{
    return peek().type == TokenType::END_OF_FILE;
}

const Token& Parser::advance()
{
    if (!isAtEnd())
    {
        current_++;
    }
    return previous();
}

bool Parser::check(const TokenType type) const
{
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::match(const TokenType type)
{
    if (check(type))
    {
        advance();
        return true;
    }
    return false;
}

bool Parser::match(const std::vector<TokenType>& types)
{
    for (const TokenType type : types)
    {
        if (check(type))
        {
            advance();
            return true;
        }
    }
    return false;
}

const Token& Parser::consume(const TokenType type, const std::string& message)
{
    if (check(type))
    {
        return advance();
    }
    
    error(message);
    throw std::runtime_error(message);
}

void Parser::error(const std::string& message)
{
    std::stringstream ss;
    const Token& token = peek();
    ss << "Error at line " << token.location.line << ", column " << token.location.column << ": " << message;
    errors_.push_back(ss.str());
    hasErrors_ = true;
}

void Parser::synchronize()
{
    advance();
    
    while (!isAtEnd())
    {
        if (previous().type == TokenType::SEMICOLON) return;
        
        switch (peek().type)
        {
            case TokenType::KEYWORD_IF:
            case TokenType::KEYWORD_WHILE:
            case TokenType::KEYWORD_FOR:
            case TokenType::KEYWORD_RETURN:
            case TokenType::KEYWORD_INT:
            case TokenType::KEYWORD_FLOAT:
            case TokenType::KEYWORD_DOUBLE:
            case TokenType::KEYWORD_CHAR:
            case TokenType::KEYWORD_BOOL:
            case TokenType::KEYWORD_VOID:
                return;
            default:
                break;
        }
        
        advance();
    }
}
