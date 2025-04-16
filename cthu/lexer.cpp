#include "lexer.hpp"

namespace cthu::reader
{
    bool lexer::compatible( cat c, char32_t ch )
    {
        if ( c == cat::comment )
            return ch != '\n';
        if ( c == cat::id_stack || c == cat::id_queue || c == cat::id_sub )
            return ch <= 255 && std::isalnum( ch );

        return false;
    }

    void lexer::next()
    {
        if ( compatible( cnow, peek() ) )
            return shift();
        else
            push();

        if ( accept( "inv", cat::kw_inv ) ||
             accept( "sub", cat::kw_sub ) )
            return;
    }
}
