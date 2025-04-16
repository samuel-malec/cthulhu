#pragma once

#include <string>
#include <string_view>
#include <brick-ptr>
#include <brick-string>

namespace cthu::reader
{
    struct source_file : brq::refcount_base<>
    {
        std::string name;
    };

    struct location
    {
        brq::refcount_ptr< source_file > doc;
        int line = 0, col = 0, byte = 0;
    };

    struct token
    {
        enum cat_t { unknown, comment,
                     kw_subr, punct_eol, punct_colon,
                     ident, arrow, bracket } cat;

        location loc;
        std::string_view data;
    };

    auto &operator<<( auto &stream, token::cat_t cat )
    {
        switch ( cat )
        {
            case token::unknown:     return stream << "unknown";
            case token::comment:     return stream << "comment";
            case token::kw_subr:     return stream << "kw_subr";
            case token::punct_eol:   return stream << "punct_eol";
            case token::punct_colon: return stream << "punct_colon";
            case token::ident:       return stream << "ident";
            case token::arrow:       return stream << "arrow";
            case token::bracket:     return stream << "bracket";
        }
    }

    struct token_sink
    {
        virtual void push( token t ) = 0;
    };

    struct token_vec : token_sink
    {
        std::vector< token > toks;

        void push( token t ) override
        {
            toks.push_back( t );
        }
    };

    struct lexer
    {
        using sv_t = std::string_view;
        using cat = token::cat_t;

        sv_t data;
        token_sink &out;
        location loc;
        cat cnow = token::unknown;
        int ptr = 0;

        char32_t peek() const
        {
            ASSERT_LT( ptr, data.size() );
            auto [ ch, rem ] = brq::decode_utf8( data.substr( ptr ) );
            return ch;
        }

        void shift( int n = 1 )
        {
            auto all = data.substr( ptr );
            auto [ ch, rem ] = brq::decode_utf8( all );
            ptr += all.size() - rem.size();

            if ( n > 1 )
                [[clang::musttail]] return shift( n - 1 );
        }

        bool empty() const { return ptr == data.size(); }
        void start( cat c ) { cnow = c; }

        bool start( std::string_view s, cat c )
        {
            if ( !peek( s ) )
                return false;
            start( c );
            shift( s.size() );
            return true;
        }

        void drop()
        {
            for ( auto c : data.substr( 0, ptr ) )
                if ( c == '\n' )
                {
                    loc.line ++;
                    loc.col = 0;
                }
                else
                    loc.col ++;

            data.remove_prefix( ptr );
            loc.byte += ptr;
            ptr = 0;
        }

        bool peek( sv_t s ) const { return peek( s.size() ) == s; }

        sv_t peek( size_t n ) const
        {
            return { data.begin() + ptr, std::min( data.size() - ptr, n ) };
        }

        bool accept( sv_t s, cat c )
        {
            if ( !peek( s ) )
                return false;
            shift( s.size() );
            push( c );
            return true;
        }

        bool accept( sv_t s, cat c, bool &b )
        {
            return b = accept( s, c );
        }

        bool skip( sv_t s, bool &b )
        {
            if ( skip( s ) )
                return b = true;
            else
                return false;
        }

        bool skip( sv_t s )
        {
            if ( peek( s ) )
                return shift( s.size() ), drop(), true;
            else
                return false;
        }

        bool peek_any( sv_t s ) const
        {
            return s.find( peek() ) != s.npos;
        }

        bool accept_any( sv_t s, cat c )
        {
            if ( peek_any( s ) )
                return shift(), push( c ), true;
            else
                return false;
        }

        sv_t token_data() const
        {
            return { data.begin(), size_t( ptr ) };
        }

        void push( cat c )
        {
            if ( ptr )
            {
                out.push( token{ c, loc, token_data() } );
                drop();
            }

            cnow = cat::unknown;
        }

        void push() { push( cnow ); }
        lexer( sv_t d, token_sink &out ) : data( d ), out( out ) {}

        bool compatible( cat c, char32_t ch );
        void next();
    };

    template< typename lexer >
    std::vector< token > lex( std::string_view data )
    {
        token_vec out;
        lexer l( data, out );

        while ( !l.empty() )
            l.next();

        return std::move( out.toks );
    }
}
