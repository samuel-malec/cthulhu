#pragma once
#include <brick-ptr>
#include <vector>
#include <map>

namespace cthu
{
    using word = uint32_t;

    struct atom
    {
        enum { stack, opname } type;
        uint16_t index = 0;
    };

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
