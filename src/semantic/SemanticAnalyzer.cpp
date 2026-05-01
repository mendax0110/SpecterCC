#include <semantic/SemanticAnalyzer.h>
#include <memory>
#include <sstream>

using namespace specter;

SemanticAnalyzer::SemanticAnalyzer() : hasErrors_(false)
{
    enterScope();
}

bool SemanticAnalyzer::analyze(const Program* program)
{
    for (auto& func : program->functions)
    {
        functions_[func->name] = func.get();
    }
    
    for (auto& func : program->functions)
    {
        analyzeFunction(func.get());
    }
    
    return !hasErrors_;
}

void SemanticAnalyzer::analyzeFunction(const FunctionDecl* func)
{
    enterScope();
    
    for (auto& param : func->parameters)
    {
        declareVariable(param->name, param->type.get());
    }
    
    if (func->body)
    {
        analyzeStatement(func->body.get());
    }
    
    exitScope();
}

void SemanticAnalyzer::analyzeStatement(Statement* stmt)
{
    if (const auto* varDecl = dynamic_cast<VariableDecl*>(stmt))
    {
        if (varDecl->initializer)
        {
            analyzeExpression(varDecl->initializer.get());
            
            if (varDecl->initializer->type && varDecl->type)
            {
                if (!typesEqual(varDecl->type.get(), varDecl->initializer->type.get()))
                {
                    error("Type mismatch in variable declaration", varDecl->location);
                }
            }
        }
        declareVariable(varDecl->name, varDecl->type.get());
    }
    else if (const auto* exprStmt = dynamic_cast<ExpressionStatement*>(stmt))
    {
        analyzeExpression(exprStmt->expression.get());
    }
    else if (const auto* block = dynamic_cast<BlockStatement*>(stmt))
    {
        enterScope();
        for (auto& s : block->statements)
        {
            analyzeStatement(s.get());
        }
        exitScope();
    }
    else if (const auto* ifStmt = dynamic_cast<IfStatement*>(stmt))
    {
        analyzeExpression(ifStmt->condition.get());
        analyzeStatement(ifStmt->thenBranch.get());
        if (ifStmt->elseBranch)
        {
            analyzeStatement(ifStmt->elseBranch.get());
        }
    }
    else if (const auto* whileStmt = dynamic_cast<WhileStatement*>(stmt))
    {
        analyzeExpression(whileStmt->condition.get());
        analyzeStatement(whileStmt->body.get());
    }
    else if (const auto* returnStmt = dynamic_cast<ReturnStatement*>(stmt))
    {
        if (returnStmt->value)
        {
            analyzeExpression(returnStmt->value.get());
        }
    }
}

void SemanticAnalyzer::analyzeExpression(Expression* expr)
{
    if (auto* intLit = dynamic_cast<IntegerLiteral*>(expr))
    {
        intLit->type = std::make_unique<BasicTypeNode>(BasicType::INT);
    }
    else if (auto* floatLit = dynamic_cast<FloatLiteral*>(expr))
    {
        floatLit->type = std::make_unique<BasicTypeNode>(BasicType::DOUBLE);
    }
    else if (auto* boolLit = dynamic_cast<BooleanLiteral*>(expr))
    {
        boolLit->type = std::make_unique<BasicTypeNode>(BasicType::BOOL);
    }
    else if (auto* strLit = dynamic_cast<StringLiteral*>(expr))
    {
        strLit->type = std::make_unique<BasicTypeNode>(BasicType::CHAR);
    }
    else if (auto* varRef = dynamic_cast<VariableRef*>(expr))
    {
        const Symbol* sym = lookupSymbol(varRef->name);
        if (!sym)
        {
            error("Undeclared variable: " + varRef->name, varRef->location);
        }
        else
        {
            varRef->type = std::make_unique<BasicTypeNode>(*dynamic_cast<BasicTypeNode*>(sym->type));
        }
    }
    else if (auto* binExpr = dynamic_cast<BinaryExpression*>(expr))
    {
        analyzeExpression(binExpr->left.get());
        analyzeExpression(binExpr->right.get());
        
        if (binExpr->left->type && binExpr->right->type)
        {
            if (!typesEqual(binExpr->left->type.get(), binExpr->right->type.get()))
            {
                error("Type mismatch in binary expression", binExpr->location);
            }
            
            if (binExpr->op == BinaryOp::EQUAL || binExpr->op == BinaryOp::NOT_EQUAL ||
                binExpr->op == BinaryOp::LESS_THAN || binExpr->op == BinaryOp::LESS_EQUAL ||
                binExpr->op == BinaryOp::GREATER_THAN || binExpr->op == BinaryOp::GREATER_EQUAL ||
                binExpr->op == BinaryOp::LOGICAL_AND || binExpr->op == BinaryOp::LOGICAL_OR) {
                binExpr->type = std::make_unique<BasicTypeNode>(BasicType::BOOL);
            }
            else if (binExpr->op == BinaryOp::ASSIGN)
            {
                binExpr->type = std::make_unique<BasicTypeNode>(*dynamic_cast<BasicTypeNode*>(binExpr->right->type.get()));
            }
            else
            {
                binExpr->type = std::make_unique<BasicTypeNode>(*dynamic_cast<BasicTypeNode*>(binExpr->left->type.get()));
            }
        }
    }
    else if (auto* unExpr = dynamic_cast<UnaryExpression*>(expr))
    {
        analyzeExpression(unExpr->operand.get());
        
        if (unExpr->operand->type)
        {
            if (unExpr->op == UnaryOp::LOGICAL_NOT)
            {
                unExpr->type = std::make_unique<BasicTypeNode>(BasicType::BOOL);
            }
            else
            {
                unExpr->type = std::make_unique<BasicTypeNode>(*dynamic_cast<BasicTypeNode*>(unExpr->operand->type.get()));
            }
        }
    }
    else if (auto* callExpr = dynamic_cast<CallExpression*>(expr))
    {
        const auto it = functions_.find(callExpr->functionName);
        if (it == functions_.end())
        {
            error("Undeclared function: " + callExpr->functionName, callExpr->location);
        }
        else
        {
            const FunctionDecl* func = it->second;
            
            if (callExpr->arguments.size() != func->parameters.size())
            {
                error("Wrong number of arguments to function " + callExpr->functionName, callExpr->location);
            }
            
            for (size_t i = 0; i < callExpr->arguments.size() && i < func->parameters.size(); ++i)
            {
                analyzeExpression(callExpr->arguments[i].get());
            }
            
            callExpr->type = std::make_unique<BasicTypeNode>(*dynamic_cast<BasicTypeNode*>(func->returnType.get()));
        }
    }
}

void SemanticAnalyzer::enterScope()
{
    scopes_.emplace_back();
}

void SemanticAnalyzer::exitScope()
{
    scopes_.pop_back();
}

void SemanticAnalyzer::declareVariable(const std::string& name, Type* type)
{
    if (!scopes_.empty())
    {
        Symbol sym;
        sym.name = name;
        sym.type = type;
        sym.isFunction = false;
        scopes_.back()[name] = sym;
    }
}

Symbol* SemanticAnalyzer::lookupSymbol(const std::string& name)
{
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it)
    {
        auto found = it->find(name);
        if (found != it->end())
        {
            return &found->second;
        }
    }
    return nullptr;
}

void SemanticAnalyzer::error(const std::string& message, const SourceLocation& loc)
{
    std::stringstream ss;
    ss << "Semantic error at line " << loc.line << ", column " << loc.column << ": " << message;
    errors_.push_back(ss.str());
    hasErrors_ = true;
}

bool SemanticAnalyzer::typesEqual(const Type *a, const Type *b)
{
    return a->equals(b);
}
