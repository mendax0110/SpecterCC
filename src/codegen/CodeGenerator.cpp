#include <codegen/CodeGenerator.h>

using namespace specter;

CodeGenerator::CodeGenerator()
    : stackOffset_(0)
    , labelCounter_(0)
    , currentScopeDepth_(0)
{

}

std::string CodeGenerator::generate(const Program* program)
{
    emit(".intel_syntax noprefix");
    emit(".text");
    
    emit("");
    emit(".globl _start");
    emitLabel("_start");
    emit("call main");
    emit("mov rdi, rax");
    emit("mov rax, 60");
    emit("syscall");
    
    for (auto& func : program->functions)
    {
        generateFunction(func.get());
    }
    
    return output_.str();
}

void CodeGenerator::generateFunction(const FunctionDecl* func)
{
    currentFunctionName_ = func->name;
    
    emit("");
    emit(".globl " + func->name);
    emitLabel(func->name);
    
    emit("push rbp");
    emit("mov rbp, rsp");
    
    enterScope();
    
    int paramOffset = 16;
    for (auto& param : func->parameters)
    {
        variableOffsets_[param->name] = paramOffset;
        paramOffset += 8;
    }
    
    std::stringstream bodyCode;
    std::swap(output_, bodyCode);
    
    if (func->body)
    {
        for (auto& stmt : func->body->statements)
        {
            generateStatement(stmt.get());
        }
    }
    
    std::stringstream functionBody;
    std::swap(output_, functionBody);
    std::swap(output_, bodyCode);
    
    if (stackOffset_ > 0)
    {
        emit("sub rsp, " + std::to_string(stackOffset_));
    }
    
    output_ << functionBody.str();
    
    exitScope();
    
    emitLabel(".L" + func->name + "_return");
    if (stackOffset_ > 0)
    {
        emit("add rsp, " + std::to_string(stackOffset_));
    }
    emit("mov rsp, rbp");
    emit("pop rbp");
    emit("ret");
    
    variableOffsets_.clear();
    stackOffset_ = 0;
}

void CodeGenerator::generateStatement(Statement* stmt)
{
    if (const auto* varDecl = dynamic_cast<VariableDecl*>(stmt))
    {
        stackOffset_ += 8;
        variableOffsets_[varDecl->name] = -stackOffset_;
        
        if (varDecl->initializer)
        {
            generateExpression(varDecl->initializer.get());
            const int offset = variableOffsets_[varDecl->name];
            const std::string offsetStr = (offset >= 0) ? "+" + std::to_string(offset) : std::to_string(offset);
            emit("mov [rbp" + offsetStr + "], rax");
        }
    }
    else if (const auto* exprStmt = dynamic_cast<ExpressionStatement*>(stmt))
    {
        generateExpression(exprStmt->expression.get());
    }
    else if (const auto* block = dynamic_cast<BlockStatement*>(stmt))
    {
        enterScope();
        for (auto& s : block->statements)
        {
            generateStatement(s.get());
        }
        exitScope();
    }
    else if (const auto* ifStmt = dynamic_cast<IfStatement*>(stmt))
    {
        const std::string elseLabel = getNewLabel("else");
        const std::string endLabel = getNewLabel("endif");
        
        generateExpression(ifStmt->condition.get());
        emit("cmp rax, 0");
        emit("je " + elseLabel);
        
        generateStatement(ifStmt->thenBranch.get());
        emit("jmp " + endLabel);
        
        emitLabel(elseLabel);
        if (ifStmt->elseBranch)
        {
            generateStatement(ifStmt->elseBranch.get());
        }
        
        emitLabel(endLabel);
    }
    else if (const auto* whileStmt = dynamic_cast<WhileStatement*>(stmt))
    {
        const std::string startLabel = getNewLabel("while_start");
        const std::string endLabel = getNewLabel("while_end");
        
        emitLabel(startLabel);
        generateExpression(whileStmt->condition.get());
        emit("cmp rax, 0");
        emit("je " + endLabel);
        
        generateStatement(whileStmt->body.get());
        emit("jmp " + startLabel);
        
        emitLabel(endLabel);
    }
    else if (const auto* returnStmt = dynamic_cast<ReturnStatement*>(stmt))
    {
        if (returnStmt->value)
        {
            generateExpression(returnStmt->value.get());
        }
        emit("jmp .L" + currentFunctionName_ + "_return");
    }
}

void CodeGenerator::generateExpression(Expression* expr)
{
    if (const auto* intLit = dynamic_cast<IntegerLiteral*>(expr))
    {
        emit("mov rax, " + std::to_string(intLit->value));
    }
    else if (const auto* floatLit = dynamic_cast<FloatLiteral*>(expr))
    {
        emit("mov rax, " + std::to_string(static_cast<int>(floatLit->value)));
    }
    else if (const auto* boolLit = dynamic_cast<BooleanLiteral*>(expr))
    {
        emit("mov rax, " + std::to_string(boolLit->value ? 1 : 0));
    }
    else if (const auto* varRef = dynamic_cast<VariableRef*>(expr))
    {
        const int offset = getVariableOffset(varRef->name);
        const std::string offsetStr = (offset >= 0) ? "+" + std::to_string(offset) : std::to_string(offset);
        emit("mov rax, [rbp" + offsetStr + "]");
    }
    else if (const auto* binExpr = dynamic_cast<BinaryExpression*>(expr))
    {
        if (binExpr->op == BinaryOp::ASSIGN)
        {
            generateExpression(binExpr->right.get());
            
            if (auto* varRef = dynamic_cast<VariableRef*>(binExpr->left.get()))
            {
                const int offset = getVariableOffset(varRef->name);
                const std::string offsetStr = (offset >= 0) ? "+" + std::to_string(offset) : std::to_string(offset);
                emit("mov [rbp" + offsetStr + "], rax");
            }
        }
        else
        {
            generateExpression(binExpr->right.get());
            emit("push rax");
            generateExpression(binExpr->left.get());
            emit("pop rcx");
            
            switch (binExpr->op)
            {
                case BinaryOp::ADD:
                emit("add rax, rcx");
                break;
            case BinaryOp::SUB:
                emit("sub rax, rcx");
                break;
            case BinaryOp::MUL:
                emit("imul rax, rcx");
                break;
            case BinaryOp::DIV:
                emit("cqo");
                emit("idiv rcx");
                break;
            case BinaryOp::MOD:
                emit("cqo");
                emit("idiv rcx");
                emit("mov rax, rdx");
                break;
            case BinaryOp::EQUAL:
                emit("cmp rax, rcx");
                emit("sete al");
                emit("movzx rax, al");
                break;
            case BinaryOp::NOT_EQUAL:
                emit("cmp rax, rcx");
                emit("setne al");
                emit("movzx rax, al");
                break;
            case BinaryOp::LESS_THAN:
                emit("cmp rax, rcx");
                emit("setl al");
                emit("movzx rax, al");
                break;
            case BinaryOp::LESS_EQUAL:
                emit("cmp rax, rcx");
                emit("setle al");
                emit("movzx rax, al");
                break;
            case BinaryOp::GREATER_THAN:
                emit("cmp rax, rcx");
                emit("setg al");
                emit("movzx rax, al");
                break;
            case BinaryOp::GREATER_EQUAL:
                emit("cmp rax, rcx");
                emit("setge al");
                emit("movzx rax, al");
                break;
            case BinaryOp::LOGICAL_AND:
                emit("and rax, rcx");
                break;
            case BinaryOp::LOGICAL_OR:
                emit("or rax, rcx");
                break;
            case BinaryOp::ASSIGN:
                break;
            }
        }
    }
    else if (const auto* unExpr = dynamic_cast<UnaryExpression*>(expr))
    {
        generateExpression(unExpr->operand.get());
        
        switch (unExpr->op)
        {
            case UnaryOp::NEGATE:
                emit("neg rax");
                break;
            case UnaryOp::LOGICAL_NOT:
                emit("cmp rax, 0");
                emit("sete al");
                emit("movzx rax, al");
                break;
        }
    }
    else if (const auto* callExpr = dynamic_cast<CallExpression*>(expr))
    {
        for (int i = callExpr->arguments.size() - 1; i >= 0; --i)
        {
            generateExpression(callExpr->arguments[i].get());
            emit("push rax");
        }
        
        emit("call " + callExpr->functionName);
        
        if (!callExpr->arguments.empty())
        {
            emit("add rsp, " + std::to_string(callExpr->arguments.size() * 8));
        }
    }
}

void CodeGenerator::emit(const std::string& instruction)
{
    output_ << "    " << instruction << "\n";
}

void CodeGenerator::emitLabel(const std::string& label)
{
    output_ << label << ":\n";
}

std::string CodeGenerator::getNewLabel(const std::string& prefix)
{
    return ".L" + prefix + std::to_string(labelCounter_++);
}

int CodeGenerator::getVariableOffset(const std::string& name)
{
    const auto it = variableOffsets_.find(name);
    if (it != variableOffsets_.end())
    {
        return it->second;
    }
    return 0;
}

void CodeGenerator::allocateVariable(const std::string& name, const int size)
{
    stackOffset_ += size;
    variableOffsets_[name] = -stackOffset_;
}

void CodeGenerator::enterScope()
{
    currentScopeDepth_++;
}

void CodeGenerator::exitScope()
{
    currentScopeDepth_--;
}
