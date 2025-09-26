#pragma once

#include "lexer.hpp"
#include "signature.hpp"
#include "structure.hpp"
#include "program.hpp"

#include <map>
#include <set>
#include <string_view>

namespace cthu::reader
{
    struct atom
    {
        enum { type, signature, structure, subroutine } what;
        uint32_t index = 0;
    };

    struct symtab
    {
        atom get( std::string_view name );
        std::map< std::string, atom, std::less<> > map;

        std::map< atom, type_t > type;
        std::map< atom, signature_t > signature;
        std::map< atom, structure_t > structure;
        std::map< atom, subroutine_t > subroutines;

        type_ptr get_type( atom );
        signature_ptr get_signature( atom );
        structure_ptr get_structure( atom );
        subroutine_ptr get_subroutine( atom );

        type_ptr get_type( std::string_view name )
        {
            return get_type( get( name ) );
        }

        signature_ptr get_signature( std::string_view name )
        {
            return get_signature( get( name ) );
        }

        structure_ptr get_structure( std::string_view name )
        {
            return get_structure( get( name ) );
        }

        subroutine_ptr get_subroutine( std::string_view name )
        {
            return get_subroutine( get( name ) );
        }
    };

    struct insn_t
    {
        atom stru, opcode;
        std::vector< atom > args;
    };

    struct sub_t
    {
        enum { invariant, pure } type;
        std::set< atom > in, out;
        std::vector< insn_t > body;
    };

    struct diag_base : brq::refcount_base<>
    {
        virtual void print( brq::string_builder &b ) const = 0;
        virtual bool is_fatal() const { return false; }
        virtual ~diag_base() = default;
    };

    using diag = brq::refcount_ptr< diag_base >;

    struct diag_list : diag_base
    {
        std::vector< diag > errs;
        void print( brq::string_builder &b ) const override;
    };

    struct diag_msg
    {
        location loc;
    };

    struct reader
    {
        symtab syms;
        std::vector< sub_t > subs;

        diag parse( std::string_view data );
    };
}
