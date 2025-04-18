#include "opcode.hpp"

/* A subroutine is a parametrized sequence of instructions where the parameters
 * equate to instruction operands (and since operands are stacks, so are
 * subroutine parameters).
 *
 * Subroutines are invoked through subroutine opcodes and invoking a subroutine
 * is semantically equivalent to taking its definition, replacing formal
 * parameters with actual parameters, and splicing the result into the caller.
 * The only actual difference is that the program obtained through the latter
 * process may fail to be finite since subroutine recursion is permitted.
 *
 * On the implementation level, parameters are always mapped to stacks 0–3 (and
 * there can be at most 4 parameters). Subroutines are not permitted to alter
 * any other stacks (in the sense that after the subroutine ends, all
 * non-parameter stacks must be in the exact same state as they were just
 * before it started). However, since local (temporary) stacks must be empty by
 * the time the subroutine ends, the machine is free to share all non-parameter
 * stacks arbitrarily between subroutine executions.
 *
 * This means that, to inline or invoke a subroutine, for each parameter, the
 * formal/actual indices can be simply swapped. Consider this situation (the
 * usual symbolic operands are replaced with actual indices here):
 *
 *     subr roundabout_add_1: 0 → 1
 *         i₃₂ const_1     → 7
 *         i₃₂ add     0 7 → 8
 *         w₃₂ move    8   → 1
 *
 *     call roundabout_add_1 7 → 8
 *
 * The call can be performed by swapping 0↔7 and 1↔8 to obtain:
 *
 *     i₃₂ const_1     → 0
 *     i₃₂ add     7 0 → 1
 *     w₃₂ move    1   → 8
 *
 * Since there is no overall effect on stacks 0 and 1 (as seen from the caller)
 * there is no concern over capture and none of the usual countermeasures need
 * to be deployed. */

namespace cthu
{
    struct structure_t
    {
        signature_ptr sig;
        std::map< opcode, opcode > map;
    };

    using structure_ptr = structure_t *;
}
