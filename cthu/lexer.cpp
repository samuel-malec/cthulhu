#include "lexer.hpp"

namespace cthu::reader
{
    bool lexer::compatible( cat c, char32_t ch )
    {
        if ( c == cat::comment )
            return ch != '\n';
        if ( c == cat::ident )
            return ch <= 255 && std::isalnum( ch ) ||
                   ch >= 0x2070 && ch < 0x20A0 ||
                   ch == U'_';

        return false;
    }

    void lexer::next()
    {
        if ( compatible( cnow, peek() ) )
            return shift();
        else
            push();

        if ( peek_any( "\t\r " ) )
            return shift(), drop();

        if ( auto c = peek(); c <= 255 && std::isalpha( c ) )
            return start( cat::ident );

        if ( accept_any( "{}[]", cat::bracket ) )
            return;

        if ( accept( "\n", cat::punct_eol ) )
            return;

        if ( accept( ":", cat::punct_colon ) )
            return;

        if ( start( ";", cat::comment ) )
            return;

        if ( accept( "subr", cat::kw_subr ) ||
             accept( "→", cat::arrow ) ||
             accept( "->", cat::arrow ) )
        {
            return;
        }

        UNREACHABLE( cnow, peek() );
    }
}
