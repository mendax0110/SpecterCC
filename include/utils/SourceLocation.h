#ifndef SPECTER_UTILS_SOURCELOCATION_H
#define SPECTER_UTILS_SOURCELOCATION_H

#include <string>
#include <utility>

namespace specter
{
    struct SourceLocation
    {
        std::string filename;
        unsigned int line;
        unsigned int column;

        explicit SourceLocation(std::string file = "", const unsigned int ln = 0, const unsigned int col = 0)
            : filename(std::move(file))
            , line(ln)
            , column(col)
        {

        }
    };
}

#endif
