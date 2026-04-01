//$TOKEN        GOSUB

#include "macro/gosubpush.hh"

    /* NOTE: GOSUB relies on a GNU extension.
     *
     * There is a way to do this with switch-cases, but there would be restrictions:
     *     - You could not nest switch-cases.
     */

    /* Note: If we did "goto *B_GOSUB_Pop();" here, it wouldn't compile on Clang++
     *       when -fresume is used: jump exits a try block. This is why we bounce
     *       the goto through the B_Return_Dispatch part in the beginning of the function.
     */
    #define B_GOSUB(label, return_label) do { B_GOSUB_Push(&&return_label); goto label; } while(0)
