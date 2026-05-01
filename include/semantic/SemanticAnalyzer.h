#ifndef SPECTER_SEMANTIC_SEMANTICANALYZER_H
#define SPECTER_SEMANTIC_SEMANTICANALYZER_H

#include <ast/AST.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

namespace specter
{
    struct Symbol
    {
        std::string name;
        Type* type;
        bool isFunction;
    };

    class SemanticAnalyzer
    {
    public:
        SemanticAnalyzer();

        bool analyze(const Program* program);

        [[nodiscard]] bool hasErrors() const { return hasErrors_; }
        [[nodiscard]] const std::vector<std::string>& getErrors() const { return errors_; }

    private:
        void analyzeFunction(const FunctionDecl* func);
        void analyzeStatement(Statement* stmt);
        void analyzeExpression(Expression* expr);

        void enterScope();
        void exitScope();

        void declareVariable(const std::string& name, Type* type);
        Symbol* lookupSymbol(const std::string& name);

        void error(const std::string& message, const SourceLocation& loc);

        static bool typesEqual(const Type* a, const Type* b);

        std::vector<std::unordered_map<std::string, Symbol>> scopes_;
        std::unordered_map<std::string, FunctionDecl*> functions_;
        bool hasErrors_;
        std::vector<std::string> errors_;
    };
}

#endif
