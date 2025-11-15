#ifndef SPECTER_CODEGEN_CODEGENERATOR_H
#define SPECTER_CODEGEN_CODEGENERATOR_H

#include <ast/AST.h>
#include <string>
#include <sstream>
#include <unordered_map>

namespace specter
{
    class CodeGenerator
    {
    public:
        CodeGenerator();

        std::string generate(const Program* program);

    private:
        void generateFunction(const FunctionDecl* func);
        void generateStatement(Statement* stmt);
        void generateExpression(Expression* expr);

        void emit(const std::string& instruction);
        void emitLabel(const std::string& label);

        std::string getNewLabel(const std::string& prefix);

        int getVariableOffset(const std::string& name);
        void allocateVariable(const std::string& name, int size);

        void enterScope();
        void exitScope();

        std::stringstream output_;
        std::unordered_map<std::string, int> variableOffsets_;
        int stackOffset_;
        int labelCounter_;
        int currentScopeDepth_;
        std::string currentFunctionName_;
    };
}

#endif
