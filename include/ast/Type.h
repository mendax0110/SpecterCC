#ifndef SPECTER_AST_TYPE_H
#define SPECTER_AST_TYPE_H

#include <string>
#include <memory>

namespace specter
{
    enum class BasicType
    {
        VOID,
        INT,
        FLOAT,
        DOUBLE,
        CHAR,
        BOOL
    };

    class Type
    {
    public:
        virtual ~Type() = default;
        virtual std::string toString() const = 0;
        virtual bool equals(const Type* other) const = 0;
    };

    class BasicTypeNode final : public Type
    {
    public:
        explicit BasicTypeNode(const BasicType type) : type_(type) {}

        [[nodiscard]] BasicType getBasicType() const { return type_; }

        [[nodiscard]] std::string toString() const override;
        bool equals(const Type* other) const override;

    private:
        BasicType type_;
    };
}

#endif
