#pragma once

#include "lexer.hpp"
#include "state.hpp"

#include <map>
#include <set>
#include <string_view>

namespace cthu::reader
{
    struct symtab
    {
        atom get( std::string_view name );
        std::map< std::string, atom, std::less<> > map;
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
