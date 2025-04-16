#include "reader.hpp"

namespace cthu::reader
{
    diag reader::parse( std::string_view s )
    {
        auto toks = lex< lexer >( s );
        return nullptr;
    }
}
