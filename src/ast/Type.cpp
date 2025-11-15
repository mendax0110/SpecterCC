#include <ast/Type.h>

using namespace specter;

std::string BasicTypeNode::toString() const
{
    switch (type_)
    {
        case BasicType::VOID: return "void";
        case BasicType::INT: return "int";
        case BasicType::FLOAT: return "float";
        case BasicType::DOUBLE: return "double";
        case BasicType::CHAR: return "char";
        case BasicType::BOOL: return "bool";
    }
    return "unknown";
}

bool BasicTypeNode::equals(const Type* other) const
{
    if (auto* otherBasic = dynamic_cast<const BasicTypeNode*>(other))
    {
        return type_ == otherBasic->type_;
    }
    return false;
}