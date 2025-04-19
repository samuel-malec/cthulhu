#pragma once
#include "stack.hpp"
#include <map>

namespace cthu
{
    struct dict : brq::refcount_base<>, std::map< uint32_t, uint32_t >
    {
        using ptr = brq::refcount_ptr< dict >;
        using std::map< uint32_t, uint32_t >::map;

        ptr checkpoint()
        {
            return ptr( new dict( *this ) );
        }
    };

    using dict_ptr  = brq::refcount_ptr< dict >;
}
