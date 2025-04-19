#pragma once
#include <brick-ptr>
#include <vector>
#include <map>

/* The state of a cthu program is rooted in set of stacks, though the values on
 * these stacks may be references to other objects (this particular
 * implementation has off-stack dictionaries and sequences, for instance).
 * However, any and all operands come from these stacks, and any off-stack
 * effects must be, ultimately, mediated by type-specific physical instructions
 * (e.g. the aforementioned dictionaries).
 *
 * Since non-determinism is built into the language, it is important that the
 * state can be efficiently rolled back to an earlier execution point (to a
 * previous fork instruction). This implementation uses linked structures to
 * represent the stacks, along with refcounting, to share as much of the common
 * parts of diverging states as possible.
 *
 * Importantly, the physical layout of the stack is only relevant to the
 * implementation of physical opcodes – the language is structured in such a
 * way that stack layout of an abstraction layer cannot be observed by any
 * higher levels. For instance, the stack may be built from 32b words, but this
 * will be invisible to the program even if there are physical operations that
 * work with 64b words.
 *
 * Likewise, 64b integers may be implemented as a structure out of 32b physical
 * operations, without using any 64b-wide physical operations. Such a structure
 * will be indistinguishable from one built out of 64b physical operations
 * (except for execution speed). However, for the rest of the program, it will
 * be impossible to tell that the 64b values are internally represented as a
 * pair of 32b values.
 *
 * All of this is enforced by the type system, and by the fact that a value may
 * only ever be directly observed by an operation that belongs to its own
 * abstraction layer (i.e. it is part of the structure attached to its type). */

namespace cthu
{
    using word = uint32_t;

    struct stack : brq::refcount_base<>
    {
        using ptr = brq::refcount_ptr< stack >;

        std::array< word, 14 > data;
        uint8_t count = 0;
        uint8_t p_count = 0;
        bool readonly = false;
        ptr parent;

        ptr checkpoint()
        {
            readonly = true;
            ptr rv( new stack );

            if ( count )
            {
                rv->parent.reset( this );
                rv->p_count = count;
            }
            else
            {
                rv->parent = parent;
                rv->p_count = parent->count;
            }

            return rv;
        }

        word pop()
        {
            ASSERT( !readonly );

            if ( count )
                return data[ --count ];

            word rv = parent->data[ --p_count ];

            if ( p_count == 0 )
            {
                parent = parent->parent;
                p_count = parent->count;
            }

            return rv;
        }

        ptr push( word w )
        {
            ASSERT( !readonly );

            if ( count < data.size() )
            {
                data[ count++ ] = w;
                return ptr( this );
            }

            readonly = true;
            ptr next( new stack );
            next->parent.reset( this );
            next->push( w );
            return next;
        }
    };

    struct dict : brq::refcount_base<>, std::map< uint32_t, uint32_t >
    {
        using ptr = brq::refcount_ptr< dict >;
        using std::map< uint32_t, uint32_t >::map;

        ptr checkpoint()
        {
            return ptr( new dict( *this ) );
        }
    };

    using stack_ptr = brq::refcount_ptr< stack >;
    using dict_ptr  = brq::refcount_ptr< dict >;

    struct state
    {
        std::vector< stack_ptr > stacks;
        std::map< uint32_t, dict_ptr > objects;

        state snapshot() /* TODO make this more efficient later */
        {
            state snap = *this;

            for ( auto &sp : stacks )
                sp = sp->checkpoint();
            for ( auto &[ key, val ] : objects )
                val = val->checkpoint();

            return snap;
        }

        void push( int stack_id, word w )
        {
            auto &s = stacks[ stack_id ];
            s = s->push( w );
        }

        word pop( int stack_id )
        {
            return stacks[ stack_id ]->pop();
        }
    };
}
